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
