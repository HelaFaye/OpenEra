# Current status and contribution-compliance follow-up — 2026-12-19

This section is authoritative for the current review state. Historical entries below are retained for traceability; where they describe older heads, queued jobs, or pending work, they are superseded by the exact-head records here.

## OpenEra PRs

### Aggregate integration candidate — [PR #22](https://github.com/HelaFaye/OpenEra/pull/22)

- Branch: `integration/all-open-prs-20261219`.
- Head: `e8bfac353779d4bb6e95e1916d9599f379332912`; base: `main` at `4512c123b1c4330e91daa361ebd2cc5c04b63573`.
- Draft, mergeable. [Exact-head workflow #50519210500](https://github.com/HelaFaye/OpenEra/actions/runs/50519210500) passed MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility docs.
- Treat #22 as an aggregate integration/CI artifact and reviewer index, not as the preferred single large feature merge. Keep focused feature PRs independently reviewable. This frozen head is also the OpenEra revision previously pinned by VexRock's FEX experiment; do not move the pin implicitly.

### Profile catalog and transactional save-store — [PR #23](https://github.com/HelaFaye/OpenEra/pull/23)

- Branch: `integration/profile-save-foundations-20261219`.
- Current source head before documentation refresh: `1ea0d2a52764d6ce1aa8752337ce4832f2ee4119`; base `main` at `4512c123b1c4330e91daa361ebd2cc5c04b63573`.
- [Exact-head workflow #50527284910](https://github.com/HelaFaye/OpenEra/actions/runs/50527284910) completed successfully on that exact source head:
  - MSVC + C++ Core Check build and CTest — passed.
  - Clang-CL build and CTest — passed.
  - clang-format and clang-tidy — passed.
  - Compatibility documentation checks — passed.
- Draft; not merged. The documentation refresh on this branch creates a new head and therefore needs a new exact-head CI result.
- The integration test uses deliberately short temporary path components to avoid a Windows legacy MAX_PATH fixture issue. This does not add or claim production long-path support.
- Profile UUIDs are OpenEra-local, not XUIDs/XUserHandles. This PR does not implement Xbox user sign-in, Xbox cloud saves, or the public XUser/XGameSave runtime exports. Keep the compatibility API matrix at XUser 0/16 and XGameSave 0/13 until those APIs themselves are implemented.

### DirectStorage physical-page destinations — [PR #24](https://github.com/HelaFaye/OpenEra/pull/24)

- Branch: `feat/dstorage-physical-pages-20261219`.
- Before base reconciliation: head `494154f9809d3295be6876827f7f76b7bcb97ffc`; its base reference lagged PR #23 at `62ac30b9d691bf2f9aef8ad548c4d0ce5d9762cb`. GitHub reported the PR non-mergeable/dirty.
- No workflow run exists for head `494154f9809d3295be6876827f7f76b7bcb97ffc`.
- Earlier [run #50524859133](https://github.com/HelaFaye/OpenEra/actions/runs/50524859133) was on the pre-formatting head `05b84baaeabde9aa50ce882968fae8854269a973`: MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-tidy, and compatibility docs passed; clang-format failed. Four formatting-only commits were added afterwards, but those changes were not yet validated at the old head.
- The preceding DirectStorage test run [#50524096499](https://github.com/HelaFaye/OpenEra/actions/runs/50524096499) had all four physical-page tests pass; a separate profile/save integration fixture failed because its temporary path was too long. The fixture was synchronized to PR #23's short-path variant without weakening assertions.
- Next acceptance criteria: incorporate the latest PR #23 base without dropping PR #24 changes, verify the merged tree and mergeability, then require a fresh exact-head Windows workflow to pass all four gates. Do not merge before this succeeds.

## Compliance audit and corrective actions

The work is **partially aligned** with `CONTRIBUTING.md`, but the process is not fully compliant yet.

- Clean-room direction: the reviewed PR descriptions and source material identify public Microsoft Learn / AMD / LLVM documentation and OpenEra-owned observations. Belobug/VIctory references are recorded as research leads; the audited PR descriptions state that no code was copied or translated from them. No proprietary SDK headers, leaked source, Microsoft binaries, keys, game dumps, or game assets were identified in the reviewed material. This is an evidence-based review of the changed work, not a blanket certification of every historical line.
- Provenance: PR #22, #23, and #24 descriptions have been revised to use the upstream PR template and contain a `Public references` section, explicit reviewer notes, testing evidence, and a truthful checklist. The DirectStorage description distinguishes Microsoft's documented 64-KiB page-number / byte-offset contract from OpenEra's local frame-number encoding.
- Commit subjects: older commits include prefixes outside the upstream allow-list (for example `fix:`, `refactor:`, `style:`, `ci:`, and `test:`). Published history is preserved; no rewrite or force-push is planned. New commits in this corrective pass use the allowed `docs:` subsystem prefix. Keep future changes on the permitted subsystem prefixes.
- PR template: PR #22/#23/#24 bodies now include `Summary`, `Reviewer notes`, `Testing`, and `Checklist`. The checklist remains unchecked where historical commit subjects or exact-head validation remain outstanding.
- Issue references: the fork's GitHub repository metadata reports `has_issues=false`. The issue search returned no local issues. Do not create or cite a fabricated issue; PR bodies disclose this constraint and link related PRs instead.
- Community coordination: no pre-work Discord announcement or issue comment was independently verified. Treat this as unverified rather than claiming the coordination requirement was met.
- Branch safety: work remains on feature/integration branches. Do not rewrite published history, force-push, or merge PRs as part of this compliance pass.
- Testing scope: Windows CI and synthetic unit tests establish only the recorded Windows build/static-analysis/test gates. They do not establish retail title compatibility, FEX/Wine success, AMD GPU execution, or physical hardware qualification.

## Documentation and source updates in this pass

- Replaced stale workstream statuses in `docs/PORTING-PLAN.md`.
- Added this authoritative status block to `docs/PORTING-PROGRESS.md`; the historical ledger below remains intact.
- Updated `COMPATIBILITY.md` to distinguish the local profile/save backend from the still-unimplemented XUser/XGameSave exports and to report DirectStorage physical-page destinations as partial/in progress.
- Added `docs/HANDOFF-2026-12-19.md` with branch pointers, validation evidence, limitations, and next actions.
- Updated `AGENTS.md` with the issue-tracker limitation so future contributions do not invent issue references.
- The DirectStorage header comment is being clarified to name the OpenEra-internal page encoding precisely; this must not be confused with a Microsoft ABI guarantee.

## Immediate next steps

1. Complete the documentation commit on PR #23, then verify CI for the resulting exact head.
2. Reconcile PR #24 to the latest PR #23 head with a forward-only merge commit whose tree contains both branches' changes; confirm GitHub reports it mergeable.
3. Run and inspect exact-head CI for PR #24 after reconciliation. Keep all still-relevant jobs running; don't cancel any non-superseded jobs.
4. Keep PRs #22–#24 as drafts pending maintainer review. Prefer reviewing/merging the focused profile/save PR #23 first, then the stacked DirectStorage PR #24.
5. Keep XUser/XGameSave adapters blocked until independent interface evidence exists. Keep BCPack data out pending separate provenance approval.

---

## 2026-12-19 — PR #23 Clang-Tidy move exception and formatting follow-up

- Exact PR #23 head `67bf49dc8d87f35ac9480eb62a6a20969ae47d6a` workflow [#50520247442](https://github.com/HelaFaye/OpenEra/actions/runs/50520247442) passed MSVC + C++ Core Check and the complete Clang-CL CTest suite, including the shortened profile/save integration fixture. Compatibility docs passed.
- The remaining clang-tidy job failed on two distinct issues: clang-format violations in `LocalSaveStore.cpp`, and `bugprone-exception-escape` because moving `std::map` can allocate/throw while `Update` move operations are required to be non-throwing.
- Removed the reported formatting defects. Reworked Update move construction and assignment to swap the change map with an empty map instead of invoking map move construction/assignment. `Abort()` clears the destination map first, and `std::map::swap` with its default equal allocator transfers the staged blob changes without allocating; this preserves transaction identity while keeping the move operations non-throwing.
- Exact-head clang-format, clang-tidy, MSVC/Core Check and Clang-CL must be rerun. PR #24 remains stacked and awaits this base's accepted checks.


## 2026-12-19 — PR #23 exact-head Windows failures and follow-up

- Exact PR #23 head `d9bad95db631d5598b8b724b96a13cc6accb9338` workflow [#50517240212](https://github.com/HelaFaye/OpenEra/actions/runs/50517240212): compatibility docs passed; MSVC + Core Check and Clang-CL each reported 338/339 tests passing. The sole failure was the new profile/save integration test at `CreateContainer("campaign")`, returning `IoError`. Existing standalone profile and save tests passed.
- The integration fixture combined the OS temp directory with a catalog/profile/title/SCID/container hierarchy and WriteFileAtomically's additional temporary-file suffix. This likely exceeded Windows' legacy MAX_PATH path limit. To keep this test focused on profile isolation, the fixture now uses short path components (`P/p/Profiles/<uuid>/T/t`). This does not claim or add production long-path support; that is a separate requirement and should be tested independently.
- Applied the exact clang-tidy corrections previously found: forward callable references, const file locks, `auto` for bit-cast sizes, const-reference path constructor parameters, unnecessary-move removal, non-nested filesystem error flow, explicit parentheses, observable cleanup diagnostics, const manifest initialization, named move parameters, explicit non-throwing private Update construction, and static constexpr style.
- Renamed the save path-safety test's constexpr identifiers to the required `kContainer`/`kBlob` naming.
- Exact-head MSVC/Core Check, Clang-CL, clang-format and clang-tidy must be rerun. PR #24 is stacked on PR #23 and needs its own exact-head checks after the base advances.
# OpenEra capability-porting progress

Updated: 2026-12-19

## Current exact-head status — 2026-12-19

### Integration candidate PR #22
- Draft [PR #22](https://github.com/HelaFaye/OpenEra/pull/22) remains at immutable head `e8bfac353779d4bb6e95e1916d9599f379332912`, based on `main`.
- Exact-head aggregate [workflow #50519210500](https://github.com/HelaFaye/OpenEra/actions/runs/50519210500) passed all four jobs: MSVC + C++ Core Check/CTest, Clang-CL/CTest, compatibility documentation, and clang-format/clang-tidy.
- This is the current integrated baseline used by VexRock's focused FEX experiment. Passing Windows CI does not establish Wine/FEX execution or GameCore/title compatibility.

### Local profile + transactional save integration — PR #23
- Draft [PR #23](https://github.com/HelaFaye/OpenEra/pull/23), branch `integration/profile-save-foundations-20261219`, current head `62ac30b9d691bf2f9aef8ad548c4d0ce5d9762cb`, based on `main`.
- Exact-head [workflow #50524036681](https://github.com/HelaFaye/OpenEra/actions/runs/50524036681) passed all four gates: MSVC + C++ Core Check/CTest, Clang-CL/CTest, compatibility docs, clang-format, and clang-tidy.
- The cross-component profile/save integration test passed in both Windows toolchain suites. The fixture uses short path components to isolate profile persistence from Windows legacy path-length constraints; this is not a claim that production long-path support has been implemented.
- The save transaction's staged change map is now owned through a move-only allocation. Exact CI passing validates this current implementation's Windows build/tests and static analysis; continue review for exception-safety, move semantics, and transaction-abort behavior.
- PR #23 remains draft and unmerged. Do not close or rewrite source PRs #4 and #8 as part of this validation.

### DirectStorage physical-page destinations — PR #24
- Draft [PR #24](https://github.com/HelaFaye/OpenEra/pull/24), branch `feat/dstorage-physical-pages-20261219`, head `05b84baaeabde9aa50ce882968fae8854269a973`, based on PR #23 at `62ac30b9d691bf2f9aef8ad548c4d0ce5d9762cb`.
- Exact-head [workflow #50524859133](https://github.com/HelaFaye/OpenEra/actions/runs/50524859133) passed MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-tidy, and compatibility documentation.
- The only failing gate was clang-format. Reported changed files: `src/Kernel/StorageShims.cpp`, `src/Kernel/StorageTransfer.cpp`, `src/Kernel/StorageTransfer.h`, `tests/StorageShimTests.cpp`, and `tests/StorageTransferTests.cpp`.
- GitHub uploaded formatter repair artifact [17324591739](https://github.com/HelaFaye/OpenEra/actions/runs/50524859133/artifacts/17324591739). Apply the formatter-generated output only to the five identified files, inspect the diff, rerun exact-head CI, and then review semantics. PR #24 remains draft and unmerged.
- Preserve the stacked base relationship: validate PR #23 before treating PR #24 as merge-ready. Do not silently merge either branch.

### Immediate next steps
1. Apply the formatter artifact to PR #24's five named files without changing storage behavior; run shell/status/diff and exact-head Windows CI.
2. Review PR #23's public API/identity semantics and transactional guarantees, then decide whether to mark ready for review. Keep local profile UUIDs distinct from XUIDs/XUser handles.
3. Decide the integration order for PR #22 and PR #23 by inspecting their overlapping CMake/test changes; they are separate heads against `main`, not a guaranteed fast-forward stack. Preserve both histories.
4. Keep XUser/XGameSave runtime adapters blocked until independent OpenEra recordings and self-authored probes establish undocumented interface behavior. Do not copy hidden GUIDs, slots, vtables, or calling conventions from VIctory or other reverse-engineered projects.

Historical entries below record earlier diagnostics and should be read as history; their stated current/pending statuses are superseded by this section.

---

## 2026-12-19 — PR #23 Clang-Tidy move exception and formatting follow-up

- Exact PR #23 head `67bf49dc8d87f35ac9480eb62a6a20969ae47d6a` workflow [#50520247442](https://github.com/HelaFaye/OpenEra/actions/runs/50520247442) passed MSVC + C++ Core Check and the complete Clang-CL CTest suite, including the shortened profile/save integration fixture. Compatibility docs passed.
- The remaining clang-tidy job failed on two distinct issues: clang-format violations in `LocalSaveStore.cpp`, and `bugprone-exception-escape` because moving `std::map` can allocate/throw while `Update` move operations are required to be non-throwing.
- Removed the reported formatting defects. Reworked Update move construction and assignment to swap the change map with an empty map instead of invoking map move construction/assignment. `Abort()` clears the destination map first, and `std::map::swap` with its default equal allocator transfers the staged blob changes without allocating; this preserves transaction identity while keeping the move operations non-throwing.
- Exact-head clang-format, clang-tidy, MSVC/Core Check and Clang-CL must be rerun. PR #24 remains stacked and awaits this base's accepted checks.


## 2026-12-19 — PR #23 exact-head Windows failures and follow-up

- Exact PR #23 head `d9bad95db631d5598b8b724b96a13cc6accb9338` workflow [#50517240212](https://github.com/HelaFaye/OpenEra/actions/runs/50517240212): compatibility docs passed; MSVC + Core Check and Clang-CL each reported 338/339 tests passing. The sole failure was the new profile/save integration test at `CreateContainer("campaign")`, returning `IoError`. Existing standalone profile and save tests passed.
- The integration fixture combined the OS temp directory with a catalog/profile/title/SCID/container hierarchy and WriteFileAtomically's additional temporary-file suffix. This likely exceeded Windows' legacy MAX_PATH path limit. To keep this test focused on profile isolation, the fixture now uses short path components (`P/p/Profiles/<uuid>/T/t`). This does not claim or add production long-path support; that is a separate requirement and should be tested independently.
- Applied the exact clang-tidy corrections previously found: forward callable references, const file locks, `auto` for bit-cast sizes, const-reference path constructor parameters, unnecessary-move removal, non-nested filesystem error flow, explicit parentheses, observable cleanup diagnostics, const manifest initialization, named move parameters, explicit non-throwing private Update construction, and static constexpr style.
- Renamed the save path-safety test's constexpr identifiers to the required `kContainer`/`kBlob` naming.
- Exact-head MSVC/Core Check, Clang-CL, clang-format and clang-tidy must be rerun. PR #24 is stacked on PR #23 and needs its own exact-head checks after the base advances.

# OpenEra capability-porting progress

Updated: 2026-12-19

## Source snapshots reviewed

- OpenEra main: 4512c123b1c4330e91daa361ebd2cc5c04b63573.
- VIctory comparison source in HelaFaye/Belobug-HUD-Audit-Handoff: 8f27949d74de1da2caf8aa597fdcd328b85ea906.
- OpenEra PR #4 transactional save store: 1e96f5e11ca67b4e6504fe74de383ebcdde85016, draft and mergeable at review time.
- OpenEra PR #8 persistent local profiles: 9c88d52a11056ac27f95bb262d3d5a87432d23ef, draft and mergeable at review time.
- OpenEra PR #23 integration head: 57db0c0bbef40696e783f9452ef98c13bbb177e0, draft, mergeable, clean against main at time of review.

PR #4 and PR #8 both target the same observed main base and both change src/Kernel/CMakeLists.txt and tests/CMakeLists.txt. Neither original PR is merged or rewritten by this work. PR #23 combines their exact heads as a two-parent integration commit and resolves the shared CMake changes additively.

## Baseline findings

| Capability | OpenEra baseline | Porting assessment |
|---|---|---|
| Local profile catalog | PR #8 adds persistent UUID-v4 OpenEra-local profiles with explicit selection. | Integrated on PR #23; do not equate UUID with XUID. |
| Transactional local saves | PR #4 adds content-addressed blobs, versioned manifests, quotas, revisions, locking, and recovery. | Integrated on PR #23; cross-component profile scope test added. |
| XUser / XGameSave | Compatibility matrix reports 0/16 and 0/13 public functions implemented. | Backend integration is not the Xbox-facing API layer; use documented exported API signatures and preserve local/offline identity semantics. Any hidden runtime-interface mapping still requires independent OpenEra evidence. |
| DirectStorage | Existing StorageShims.cpp implements queues, file reads, and zlib; BCPack and physical-page destinations are reported unsupported in code. | Next port candidate: physical-page destinations using OpenEra PhysicalMemory. BCPack algorithm/data provenance remains a separate decision. |
| Audio | Existing AudioShims.cpp implements APU allocation/address mapping and partial SHAPE setup; audio processing is not complete. | XMA2 decoder is a port candidate; full SHAPE mixing/DSP remains out of scope for this step. |
| Texture layout | TextureLayout.cpp and TextureComputer.cpp already calculate RDNA2 layouts. | Focus on descriptor/resource flow and shader sampling, not duplicating layout code. |
| Shader / GPU | Native RDNA2-to-DXIL pipeline and unified-memory foundations exist; several resource, texture, and pipeline-state paths remain incomplete. | Longer-term, correctness-first workstream. |

## Work completed

- Created branch integration/profile-save-foundations-20261219 from a two-parent merge commit containing the exact PR #4 and PR #8 heads.
- Combined both production source lists and both test source lists in the kernel/test CMake files.
- Added tests/LocalProfileSaveIntegrationTests.cpp, proving that two OpenEra-local profile IDs see separate save namespaces and that the first profile's data persists after switching away and back.
- Added AGENTS.md with OpenEra clean-room/provenance and verification rules.
- Added docs/PORTING-PLAN.md and this progress record.
- Opened draft PR #23: https://github.com/HelaFaye/OpenEra/pull/23.
- Verified PR #23 head 57db0c0bbef40696e783f9452ef98c13bbb177e0 is mergeable and mergeable_state is clean against main SHA 4512c123b1c4330e91daa361ebd2cc5c04b63573.

## CI and validation ledger

| Check | Result | Evidence |
|---|---|---|
| PR #4 / PR #8 mergeability | Both mergeable, both draft | GitHub PR metadata checked 2026-12-19 |
| PR #23 mergeability | Mergeable; clean | GitHub pull request metadata for head 57db0c0bbef40696e783f9452ef98c13bbb177e0 |
| PR #23 Actions workflow | No run was created; repository Actions runs endpoint returned total_count=0, and PR head had no check runs or status contexts | Not a pass. Workflow file .github/workflows/ci.yml exists and defines Windows MSVC/Core Check, Clang-CL, docs, and lint jobs. Actions are not currently running/visible for this repository. |
| Combined Windows build and tests | Not run | No Windows runner was available through the current tool connection; source-only mergeability does not prove compilation. |
| New profile/save integration test | Added, not executed | tests/LocalProfileSaveIntegrationTests.cpp; exact-head CI required. |

## Clean-room and provenance decisions

- OpenEra CONTRIBUTING.md is authoritative.
- Do not import VIctory's undocumented runtime provider GUIDs or vtable slots. Microsoft Learn documents XUser and XGameSave function signatures and the xgameruntime.lib import library; use that public surface for named exports where applicable. Hidden QueryApiImpl mappings must be independently observed by OpenEra.
- VIctory's BCPack table file is explicitly exceptional; no table data is copied as part of this work.
- VIctory's XMA2 implementation is a separate code-plus-data review. Verify exact source revision, notices, dependencies, and table provenance before adapting.
- No game assets, proprietary binaries, dumps, or title-derived material are part of this branch.

## Next steps

1. Get Actions execution available for OpenEra PRs, or use an equivalent Windows environment, and run the exact PR #23 head through MSVC/Core Check, Clang-CL, docs, clang-format, clang-tidy, and CTest.
2. Address any compile or test findings before considering PR #23 ready to merge.
3. Implement documented XUser/XGameSave exports using the local profile/save backends only with explicit local/offline semantics; do not invent Xbox credentials or cloud behavior.
4. Implement DirectStorage physical-page destinations using PhysicalMemory and focused Windows tests.
5. Review BCPack source and data provenance separately, then revisit XMA2 decoding and graphics/resource correctness.

Update this file on each substantive porting PR with exact commit, CI URL, completed/failed/skipped checks, limitations, and next steps.


## 2026-12-19 — make Update move construction genuinely non-throwing

Exact-head Core Check and clang-tidy runs [#50522979138](https://github.com/HelaFaye/OpenEra/actions/runs/50522979138) and [#50523260218](https://github.com/HelaFaye/OpenEra/actions/runs/50523260218) rejected a map-valued `Update` move constructor: MSVC's `std::map` default/move internals can allocate a sentinel node, so simply swapping with a default-constructed map did not establish a non-throwing move. The earlier idea of marking that constructor `noexcept` was therefore not adopted.

The staged changes now allocate the `ChangeMap` only in the private active-update constructor, where allocation failure is caught by `WithStoreLock`. The move constructor and move assignment transfer a `std::unique_ptr<ChangeMap>`, which is non-allocating and non-throwing. A default/inactive `Update` keeps a null map and all write/submit methods reject an inactive or null-map state. The private state/container/revision constructor remains potentially throwing, correctly reflecting its allocations.
