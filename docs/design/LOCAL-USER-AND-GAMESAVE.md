# Local XUser identity and XGameSave design

**Status:** Proposed architecture; no runtime functions are implemented by this document.

## Repository and source constraints

The repository has no root `AGENTS.md` on the audited `main` revision. This proposal follows [CONTRIBUTING.md](../../CONTRIBUTING.md): use public Microsoft documentation, observable behavior from original test programs, and compatible open-source material with explicit attribution. Do not copy GDK headers, proprietary SDK material, or undocumented layouts.

The relevant baseline is OpenEra commit `4512c123b1c4330e91daa361ebd2cc5c04b63573`. At that baseline, the compatibility matrix records XUser as 0/16 and XGameSave as 0/13. XAsync and XTaskQueue are already implemented and can underpin asynchronous user/provider operations.

## Goals and explicit non-goals

The first implementation target is a **local, offline user and save provider** that lets titles relying on basic player identity and save storage run without requiring Xbox network services.

This is not an Xbox account implementation. It does not authenticate users, mint or emulate Xbox Services IDs (XUIDs), show the Xbox account picker, call Xbox services, synchronize saves to the cloud, or emulate cross-device save locks. Do not report these capabilities as implemented.

A later, separately reviewed identity adapter may expose a real XUID only when a supported host integration has authenticated the user and the user has granted any required consent. That adapter must not be a prerequisite for local profile storage.

## Identity model

Keep three identifiers distinct:

| Identifier | Lifetime and purpose | Persistence |
| --- | --- | --- |
| `LocalProfileId` | OpenEra-owned profile key used to scope local configuration and saves | Stable across OpenEra sessions |
| `XUserLocalId` | GDK session identifier returned for an `XUserHandle`; duplicated handles refer to the same session user | Session-only; never use as a cross-session save key |
| XUID | Xbox Services identity used for Xbox services and title-callable UI | Absent for an offline-only profile; never fabricate |

Microsoft's XUser conceptual documentation explicitly distinguishes the session-scoped local ID from the Xbox Services ID. It also states that XUser state concerns Xbox-services sign-in, not network reachability. Accordingly:

- A local OpenEra profile must have a persistent, randomly generated profile key. Its display label is local metadata, not proof of an Xbox gamertag.
- The local profile service may create an OpenEra-local session handle, but that handle is not automatically an Xbox `XUserHandle`. An opaque `XUserLocalId` is assigned only inside a deliberate XUser adapter; duplicated handles in that adapter preserve the same session ID.
- In strict GDK mode, an offline OpenEra profile alone does not produce an Xbox user handle. If an opt-in local-only compatibility extension later exposes such a handle, its state must be `SignedOut` of Xbox services. Do not use network reachability as a substitute for XUser state.
- `XUserGetId` must not return a made-up XUID. Until an authenticated identity provider exists, return a documented failure appropriate to the unsupported Xbox identity operation.
- Do not fabricate a gamertag, age group, gamer picture, guest relationship, or Xbox privilege decision from a Windows account name. Unknown identity-dependent properties remain unavailable; privilege checks fail conservatively.
- The documented `AddDefaultUserSilently` option means the system's existing default Xbox user who launched the game. It does **not** mean "select an OpenEra local profile". OpenEra must not silently substitute a local profile and claim stock GDK behavior.
- The first milestone should therefore build and test the OpenEra-local profile/handle service separately from the exported GDK `XUserAddAsync` contract. If an opt-in local-only compatibility mode is later offered, document it as an intentional behavioral divergence and keep its local profile handle distinct from an authenticated Xbox user.
- In strict GDK-compatibility mode, `XUserAddAsync(AddDefaultUserSilently)` must return the appropriate no-default-user failure when no real supported Xbox identity source exists. Account-picker and other UI flows remain unsupported until OpenEra has an explicit UI implementation and a real identity source.
- `XUserAddAsync` and `XUserAddResult` must use the existing XAsync contract. Callbacks and change notifications must use XTaskQueue semantics rather than invoking title callbacks on arbitrary worker threads.

The initial host profile selection mechanism should be explicit and deterministic (for example, an OpenEra profile setting or launch option). It selects only an OpenEra-local profile; it does not create, authenticate, or imply an Xbox account, XUID, Windows Microsoft account, or Xbox-services sign-in.

## XUser implementation stages

1. **OpenEra-local profile core.** Add a profile value object, persistent profile key, explicit selection, and filesystem-safe profile metadata. This service is not an Xbox identity API.
2. **Strict XUser adapter.** Implement the documented XUser signatures only when a supported source can provide an actual Xbox user. Enforce handle reference counting, session-scoped local IDs, and stale/double-close validation. A silent default-user request with no real default Xbox user returns the documented no-default-user failure.
3. **Optional local-only XUser extension.** Consider this only as an explicit non-GDK compatibility mode. Its handles must be distinguishable from authenticated Xbox users; state is signed out, XUID/gamertag/age/picture and Xbox privileges are unavailable, and titles requiring those properties remain incompatible.
4. **Notifications.** Implement registration tokens, callback queue selection, unregister/wait semantics, and tests for registration lifetime and callback ordering. Emit only real local profile/session changes; do not synthesize Xbox sign-in or account-change events.

Every exported signature and status value must be written from public documentation; add ABI packing/size assertions and tests before registering the export. No GDK header may be included.

## XGameSave local-provider model

The documented `XGameSaveInitializeProvider` contract takes an Xbox Live `XUserHandle`, a service configuration ID (SCID), and a `syncOnDemand` choice. Microsoft also requires a title ID and SCID configured for the Xbox service. Consequently, an OpenEra-local profile is **not** a valid substitute for an authenticated Xbox Live user, and a local provider is **not** the same thing as the Xbox service-backed provider.

The first implementation milestone should be a separate local save-store backend keyed by OpenEra's `LocalProfileId`, title identity, and validated SCID. Any later adapter that exposes the tracked `XGameSave*` exports in local-only mode must be an explicit compatibility extension, not represented as exact GDK behavior. In particular, `syncOnDemand=true` cannot be honored locally and must fail with a documented/appropriate unsupported result. `syncOnDemand=false` may map to local-only storage only under that explicit extension; it must not claim that a service provider or cloud sync exists.

The public XGameSave documentation describes containers and blobs, explicit provider/container/update handles, atomic updates, and user/title quotas. The local store adopts the safe local transaction properties without claiming the Xbox cloud-service semantics.

Proposed namespace:

`%LOCALAPPDATA%\\OpenEra\\Users\\<LocalProfileId>\\Saves\\<TitleIdentity>\\<ScidHash>\\`

- `TitleIdentity` must be derived from validated title metadata, not an arbitrary path supplied by a title.
- `ScidHash` is a stable hash of the validated service configuration ID; the clear-text SCID may be retained in a validated manifest for diagnosis. The SCID is namespace data only in local-only mode; it does not prove Xbox service registration or entitlement.
- Container and blob names must be validated and encoded safely. Do not concatenate untrusted names into filesystem paths.
- Provider, container, and update handles use validated registries so invalid or stale handles fail cleanly.
- A provider lock is exclusive for the local profile/title/configuration namespace. It is a local process/filesystem lock, not a cloud or cross-device lock.
- An update stages all blob writes/deletes. A commit publishes the complete container revision atomically; any failed validation, quota check, write, or replacement leaves the previous committed revision intact.
- Keep a versioned manifest and content checksums. On load, reject malformed or inconsistent manifests and preserve recoverable prior data rather than treating partially written state as authoritative.
- Enforce the documented 16 MiB maximum for an update and 256 MiB maximum per user/title, subject to the exact current GDK contract and any more restrictive host policy. `XGameSaveGetRemainingQuota` reports the actual remaining local quota.
- Close local-store session handles on title suspend/termination and require reinitialization after resume. This is OpenEra lifecycle behavior; it must not be described as proof of Xbox service-provider lifecycle compatibility.
- Do not claim cloud synchronization, sync conflict resolution, offline cloud-cache behavior, service registration, or cross-device locks. If a caller requests sync behavior that cannot be represented locally, return an explicit unsupported result rather than pretending it succeeded.
- The local store is OpenEra-private and is not interoperable with the Xbox PC `wgs` save namespace or existing Xbox-synchronized saves. Do not import or overwrite that namespace.

The 13 calls currently tracked by OpenEra's compatibility matrix should be implemented as a coherent set: provider initialization (sync and async/result), provider close, remaining quota, container create/close/enumeration, update create/close/submit, blob write, and blob read. Keep any additional public XGameSave API outside this tracked set explicitly marked as unsupported until it is audited.

## Transaction and failure guarantees

- Validate all update operations before touching committed data.
- Enforce the per-update size limit cumulatively across all writes, not independently per blob.
- Each blob may be modified at most once in an update, consistent with the documented contract.
- Stage on the same filesystem as the committed container, flush staged files, then atomically replace the manifest/revision pointer.
- Treat a commit as all-or-nothing for one container. Do not promise atomicity across multiple containers.
- Preserve the old committed revision after an interrupted or failed transaction; clean orphaned staging data only after recovery has established the committed revision.
- Serialize competing writers for the same local container, including multiple OpenEra processes.
- Close or invalidate update handles according to the documented API lifecycle after submit/failure; test all close paths.

## Test plan

All tests use synthetic title metadata and generated save data. No retail packages, keys, title payloads, console profiles, or proprietary assets belong in the repository or CI.

### XUser

- Strict GDK mode returns the no-default-user result when no authenticated Xbox identity source is available.
- An opt-in local-only profile mode, if implemented, is tested separately and is explicitly marked as non-GDK behavior; UI-required options fail until an approved UI and identity provider exist.
- Session local IDs are unique in a session, are shared by duplicated handles, and are not the persistent profile key.
- Duplicated-handle close order, final close, invalid handles, stale handles, and double close.
- Signed-out state for local-only profiles; no fabricated XUID, gamertag, age, picture, or Xbox service privilege.
- XAsync result retrieval, cancellation, callback queue selection, change-event registration/unregistration, and callback lifetime.

### XGameSave

- Provider creation, same-profile namespace isolation, cross-profile isolation, and exclusive provider lock behavior.
- Create/open/enumerate/close containers; validate names and stale handles.
- Read missing blobs, read multiple blobs, overwrite blobs, and empty data.
- Submit multi-blob updates atomically; reject duplicate modifications within an update.
- Verify the cumulative 16 MiB update limit and 256 MiB title/profile quota.
- Inject failures at staging, flush, and publication; verify the previous committed revision remains readable.
- Reopen after process restart; recover from interrupted staging and malformed manifests without discarding the last good revision.
- Concurrent process writers and provider close/reinitialization across simulated suspend/resume.
- Assert no network access, Xbox account registration, WGS interoperability, or cloud-sync success is reported by the local provider.

## Public references

- Microsoft Learn, [User identity and XUser](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/user/player-identity-xuser): XUID versus session local ID and user state.
- Microsoft Learn, [XUser API contents](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/xuser_members): public function surface.
- Microsoft Learn, [XUserAddAsync](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xuseraddasync): silent default-user option and asynchronous result flow.
- Microsoft Learn, [XUserGetLocalId](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xusergetlocalid): session-scoped identifier.
- Microsoft Learn, [XUserGetId](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xusergetid): XUID retrieval and the UI-resolution error when required.
- Microsoft Learn, [XUserAddOptions](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/enums/xuseraddoptions): `AddDefaultUserSilently` selects the system default user, not an arbitrary local profile.
- Microsoft Learn, [XGameSaveInitializeProvider](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesaveinitializeprovider): requires an Xbox Live user, SCID, and service-oriented provider initialization.
- Microsoft Learn, [XUser state model](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/user/player-identity-xuser): signed-in/signing-out/signed-out state is Xbox-services authentication state, not network state.
- Microsoft Learn, [XGameSave overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/game-save/xgamesave): provider lifecycle, container/blob model, quotas, and update semantics.
- Microsoft Learn, [XGameSaveCreateUpdate](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavecreateupdate): transactional update design.
- Microsoft Learn, [XGameSaveSubmitBlobWrite](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavesubmitblobwrite): blob write semantics and limits.
- Microsoft Learn, [XGameSaveSubmitUpdate](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavesubmitupdate): update submission and documented errors.
- Belobug HUD Audit Handoff, [PR #7](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/pull/7), `xgamesave.rs` (GPL-3.0-or-later): a compatible research reference for transactional local save handling and recovery. It is a Rust implementation; this design takes no code from it and does not translate its implementation.
