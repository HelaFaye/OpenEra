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
- Each game session assigns an opaque local ID to the selected profile. Duplicating a user handle preserves the same local ID; closing one handle must not invalidate remaining duplicates.
- An offline-only profile is reported as signed out of Xbox services. Do not use the network state as a substitute for XUser state.
- `XUserGetId` must not return a made-up XUID. Until an authenticated identity provider exists, return a documented failure appropriate to the unsupported Xbox identity operation.
- Do not fabricate a gamertag, age group, gamer picture, guest relationship, or Xbox privilege decision from a Windows account name. Unknown identity-dependent properties remain unavailable; privilege checks fail conservatively.
- Only the documented silent-default-user path can be considered for a no-UI first phase of `XUserAddAsync`. Account-picker and other UI flows remain unsupported until OpenEra has an explicit UI implementation.
- `XUserAddAsync` and `XUserAddResult` must use the existing XAsync contract. Callbacks and change notifications must use XTaskQueue semantics rather than invoking title callbacks on arbitrary worker threads.

The initial host profile selection mechanism should be explicit and deterministic (for example, an OpenEra profile setting or launch option). Do not silently equate the Windows login name, SID, or Microsoft account with an Xbox identity.

## XUser implementation stages

1. **Profile and handle core.** Add a profile value object, per-session user table, opaque handle registry, reference counting, and stale/double-close validation. Separate stable profile identity from session-local ID generation.
2. **Local, non-identity-dependent calls.** Implement the documented local ID, handle duplication/close, default-user add/result, state, and guest-state behavior where the public contract can be honored exactly.
3. **Identity-dependent calls.** Leave XUID, gamertag, age, picture, account-picker UI, and Xbox privilege/service behavior unavailable unless a public contract and a real source of the required data exist. Never return invented account data to improve a compatibility percentage.
4. **Notifications.** Implement registration tokens, callback queue selection, unregister/wait semantics, and tests for registration lifetime and callback ordering. Emit only real local profile/session changes.

Every exported signature and status value must be written from public documentation; add ABI packing/size assertions and tests before registering the export. No GDK header may be included.

## XGameSave local-provider model

The public XGameSave documentation describes a provider associated with a user and configuration ID, containers and blobs, explicit provider/container/update handles, and atomic updates. The provider manages a user/title save lock and may synchronize with a service. The local OpenEra provider will implement only the local storage portion.

Proposed namespace:

`%LOCALAPPDATA%\\OpenEra\\Users\\<LocalProfileId>\\Saves\\<TitleIdentity>\\<ConfigurationIdHash>\\`

- `TitleIdentity` must be derived from validated title metadata, not an arbitrary path supplied by a title.
- `ConfigurationIdHash` is a stable hash of the provider's configuration ID; the clear-text value may be retained in a validated manifest for diagnosis.
- Container and blob names must be validated and encoded safely. Do not concatenate untrusted names into filesystem paths.
- Provider, container, and update handles use validated registries so invalid or stale handles fail cleanly.
- A provider lock is exclusive for the local profile/title/configuration namespace. It is a local process/filesystem lock, not a cloud or cross-device lock.
- An update stages all blob writes/deletes. A commit publishes the complete container revision atomically; any failed validation, quota check, write, or replacement leaves the previous committed revision intact.
- Keep a versioned manifest and content checksums. On load, reject malformed or inconsistent manifests and preserve recoverable prior data rather than treating partially written state as authoritative.
- Enforce the documented 16 MiB maximum for an update and 256 MiB maximum per user/title, subject to the exact current GDK contract and any more restrictive host policy. `XGameSaveGetRemainingQuota` reports the actual remaining local quota.
- Close provider handles on title suspend/termination and require reinitialization after resume, matching the documented provider lifecycle.
- Do not claim cloud synchronization, sync conflict resolution, offline cloud-cache behavior, or cross-device locks. If a caller requests a sync behavior that cannot be represented locally, return a documented unsupported result rather than pretending it succeeded.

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

- Silent default-user path with and without an explicitly selected local profile.
- UI-required options fail cleanly until an approved UI exists.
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
- Assert no network access or cloud-sync success is reported by the local provider.

## Public references

- Microsoft Learn, [User identity and XUser](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/user/player-identity-xuser): XUID versus session local ID and user state.
- Microsoft Learn, [XUser API contents](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/xuser_members): public function surface.
- Microsoft Learn, [XUserAddAsync](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xuseraddasync): silent default-user option and asynchronous result flow.
- Microsoft Learn, [XUserGetLocalId](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xusergetlocalid): session-scoped identifier.
- Microsoft Learn, [XUserGetId](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/functions/xusergetid): Xbox Services ID and consent requirements.
- Microsoft Learn, [XGameSave overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/game-save/xgamesave): provider lifecycle, container/blob model, quotas, and update semantics.
- Microsoft Learn, [XGameSaveCreateUpdate](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavecreateupdate): transactional update design.
- Microsoft Learn, [XGameSaveSubmitBlobWrite](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavesubmitblobwrite): blob write semantics and limits.
- Microsoft Learn, [XGameSaveSubmitUpdate](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xgamesave/functions/xgamesavesubmitupdate): update submission and documented errors.
- Belobug HUD Audit Handoff, [PR #7](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/pull/7), `xgamesave.rs` (GPL-3.0-or-later): a compatible research reference for transactional local save handling and recovery. It is a Rust implementation; this design takes no code from it and does not translate its implementation.
