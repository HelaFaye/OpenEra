## 2026-12-19 — PR #24 DirectStorage tidy and bounds-safe test follow-up

- PR #24 exact head `45a1b71235a8af1f2b054664fce78a6dd1d550dc` had not yet passed the stacked profile/save integration test inherited from PR #23; that shared fixture now has its path-length correction on PR #23 and will be retested after the base is advanced.
- The DirectStorage-specific clang-tidy log identified implicit boolean-to-`uint64_t` page-rounding terms, an unparenthesized division/addition expression, two best-effort empty catches, non-`k` constexpr test identifiers, a non-const GUID, a late member initialization, and unchecked test array indexing.
- Page-count rounding now casts the boolean term explicitly and groups division before addition. Cleanup-only catches now carry a narrow same-line `NOLINT(bugprone-empty-catch)` reason. Tests use `kData`/`kSource`/`kCompressed`/`kExpected`, initialize the allocated page count in the constructor initializer list, make the GUID const, and use bounded spans/subspan/front rather than dynamically indexed raw arrays.
- Clang-format and exact-head Windows CTest/Clang-Tidy remain pending. The physical-page implementation is still synthetic/Windows-unit-test coverage; no Xbox hardware behavior or title qualification is claimed.

# OpenEra capability-porting progress

Updated: 2026-12-19

## Current stacked-branch snapshot

- PR #23 base branch: `integration/profile-save-foundations-20261219`, head `5a0daa66dd0a7e8e03631d53727677c73c5ff59f`, draft and mergeable against main `4512c123b1c4330e91daa361ebd2cc5c04b63573`.
- PR #24 base branch: `integration/profile-save-foundations-20261219`, incorporating PR #23 head `5a0daa66dd0a7e8e03631d53727677c73c5ff59f` through a two-parent update commit; the PR #24 head before the shim-level test change in this revision was `813c216aa7cf89cb154683524d8be7d7b6bdc2ba`.
- CI workflow repair-artifact support is present on both branches. If formatting fails, the lint job runs clang-tidy, exports clang-format output for the affected C++ files, then still fails the overall formatting gate. The new shim integration test is included in that repair list.
- Latest runs checked before this source/test change: PR #23 run #50515327342 and PR #24 run #50515436087 were queued. No Windows build, clang-tidy, or CTest pass had been recorded. Earlier queued runs were cancelled when their branch heads changed; they are not validation evidence.
- The earlier completed PR #24 run #50513108266 remains a failure on an older head: formatter failure and MSVC/Core Check compilation diagnostics. Subsequent source fixes addressed the reported C26472/C26496/C26446/C26481 and C4702 findings, but require exact-head reruns.

## Source snapshots reviewed

- OpenEra main: 4512c123b1c4330e91daa361ebd2cc5c04b63573.
- VIctory comparison source in HelaFaye/Belobug-HUD-Audit-Handoff: 8f27949d74de1da2caf8aa597fdcd328b85ea906.
- OpenEra PR #4 transactional save store: 1e96f5e11ca67b4e6504fe74de383ebcdde85016, draft and mergeable at review time.
- OpenEra PR #8 persistent local profiles: 9c88d52a11056ac27f95bb262d3d5a87432d23ef, draft and mergeable at review time.
- OpenEra PR #23 profile/save integration branch head: 04452fc92ea9fc66f45e517aa0c1bff82bd0269e, draft, mergeable, clean against main at time of review.
- OpenEra PR #24 DirectStorage physical-page support: implementation commits fbf0f405f8e115cd54d4b8a5e56be061a0cd3474, 8394c8803e02e5d7af81572328516f07f8881ade, 95faf38f3e68823b65a53aa969b29af05cfc9056, b7cef7f658d35651e130af34a384224ccef1cf83; documentation snapshot before CI `5e1016561990ae9918ba3db1d376e2a369990f47`. PR #24 is stacked on PR #23.

PR #4 and PR #8 both target the same observed main base and both change src/Kernel/CMakeLists.txt and tests/CMakeLists.txt. Neither original PR is merged or rewritten by this work. PR #23 combines their exact heads as a two-parent integration commit and resolves the shared CMake changes additively.

## Baseline findings

| Capability | OpenEra baseline | Porting assessment |
|---|---|---|
| Local profile catalog | PR #8 adds persistent UUID-v4 OpenEra-local profiles with explicit selection. | Integrated on PR #23; do not equate UUID with XUID. |
| Transactional local saves | PR #4 adds content-addressed blobs, versioned manifests, quotas, revisions, locking, and recovery. | Integrated on PR #23; cross-component profile scope test added. |
| XUser / XGameSave | Compatibility matrix reports 0/16 and 0/13 public functions implemented. | Backend integration is not the Xbox-facing API layer; use documented exported API signatures and preserve local/offline identity semantics. Any hidden runtime-interface mapping still requires independent OpenEra evidence. |
| DirectStorage | Existing StorageShims.cpp implements queues, file reads, and zlib; BCPack and physical-page destinations were unsupported before this work. | PR #24 adds physical-page destinations for raw and zlib output through OpenEra PhysicalMemory. BCPack remains unsupported pending separate algorithm/data provenance review. |
| Audio | Existing AudioShims.cpp implements APU allocation/address mapping and partial SHAPE setup; audio processing is not complete. | XMA2 decoder is a port candidate; full SHAPE mixing/DSP remains out of scope for this step. |
| Texture layout | TextureLayout.cpp and TextureComputer.cpp already calculate RDNA2 layouts. | Focus on descriptor/resource flow and shader sampling, not duplicating layout code. |
| Shader / GPU | Native RDNA2-to-DXIL pipeline and unified-memory foundations exist; several resource, texture, and pipeline-state paths remain incomplete. | Longer-term, correctness-first workstream. |

## Work completed

### Profile and save foundations (PR #23)

- Created branch integration/profile-save-foundations-20261219 from a two-parent merge commit containing the exact PR #4 and PR #8 heads.
- Combined both production source lists and both test source lists in the kernel/test CMake files.
- Added tests/LocalProfileSaveIntegrationTests.cpp, proving that two OpenEra-local profile IDs see separate save namespaces and that the first profile's data persists after switching away and back.
- Added AGENTS.md with OpenEra clean-room/provenance and verification rules.
- Added docs/PORTING-PLAN.md and this progress record.
- Opened draft PR #23: https://github.com/HelaFaye/OpenEra/pull/23.
- Verified PR #23 head 04452fc92ea9fc66f45e517aa0c1bff82bd0269e is mergeable against main SHA 4512c123b1c4330e91daa361ebd2cc5c04b63573.

### DirectStorage page destinations (PR #24)

- Added src/Kernel/StorageTransfer.h/.cpp. The helper validates the XMem page-number representation, requires 64 KiB-aligned page numbers and an in-page offset, reserves a temporary 64 KiB-entry mapping through PhysicalMemory, maps the listed pages, copies the payload at DestinationPageOffset, and releases the mapping.
- Updated StorageShims.cpp to resolve the page list at request execution time (after the queue's Submit), and to write both uncompressed and zlib-inflated payloads to physical pages. Ordinary address destinations retain their existing direct path.
- Added tests/StorageTransferTests.cpp for a write crossing a 64 KiB boundary, preserving bytes around the write, invalid/zero/misaligned/unallocated page entries, insufficient page lists, and invalid offsets. Tests are registered in CMake.
- BCPack remains explicitly unsupported; no code or tables from VIctory's exceptional BCPack table file were copied.
- Opened stacked draft PR #24: https://github.com/HelaFaye/OpenEra/pull/24, based on PR #23.

## CI and validation ledger

| Check | Result | Evidence |
|---|---|---|
| PR #4 / PR #8 mergeability | Both mergeable, both draft | GitHub PR metadata checked 2026-12-19 |
| PR #23 mergeability | Mergeable; clean | GitHub pull request metadata for head 57db0c0bbef40696e783f9452ef98c13bbb177e0 |
| PR #23 Actions workflow | No run was created at time of the initial audit | The workflow definition exists; no exact-head result was available for PR #23. |
| PR #24 Actions run #50512430955 | Created for intermediate head 8394c8803e02e5d7af81572328516f07f8881ade, then all four jobs were cancelled after follow-up code-review commits | Cancelled; no pass/fail evidence. |
| PR #24 Actions run #50513108266 | Manually dispatched for exact head 5e1016561990ae9918ba3db1d376e2a369990f47 | In progress at last poll. Compatibility docs passed. clang-format failed with 211 formatting diagnostics across LocalProfileStore.cpp, LocalSaveStore.cpp, StorageShims.cpp, StorageTransfer.cpp/.h, LocalProfileStoreTests.cpp, and StorageTransferTests.cpp; clang-tidy was skipped. MSVC + Core Check configured successfully, then compilation failed. Clang-CL was still queued and had no result. |
| MSVC + Core Check findings | Compile failed; tests skipped | StorageTransfer.cpp: C26472 integer conversions (lines 43, 51, 81, 82) and C26496 non-const span (line 81). StorageShims.cpp: C26472 conversions (lines 279, 282), C26446 unchecked indexing and C26481 pointer arithmetic (line 285). LocalSaveStore.cpp: C4702 unreachable code around the provider-directory emptiness check (line 510). No runtime tests ran. |
| Combined Windows build and tests | Not passed | One compiler configuration reached compile and failed; no CTest run completed. The Clang-CL job was queued at last poll. |
| Profile/save integration test | Added, not executed | tests/LocalProfileSaveIntegrationTests.cpp; exact-head CI required. |
| DirectStorage page transfer tests | Added, not executed | tests/StorageTransferTests.cpp; exact-head Windows CI required. |

## Clean-room and provenance decisions

- OpenEra CONTRIBUTING.md is authoritative.
- Do not import VIctory's undocumented runtime provider GUIDs or vtable slots. Microsoft Learn documents XUser and XGameSave function signatures and the xgameruntime.lib import library; use that public surface for named exports where applicable. Hidden QueryApiImpl mappings must be independently observed by OpenEra.
- VIctory's BCPack table file is explicitly exceptional; no table data is copied as part of this work.
- VIctory's XMA2 implementation is a separate code-plus-data review. Verify exact source revision, notices, dependencies, and table provenance before adapting.
- No game assets, proprietary binaries, dumps, or title-derived material are part of this branch.

## Next steps

1. Fix the MSVC diagnostics in StorageTransfer.cpp and StorageShims.cpp using checked/narrow conversions and span-based page-list access; fix the unreachable provider-directory iteration in LocalSaveStore.cpp. These fixes belong in the shared profile/save foundation and DirectStorage PR stack as applicable.
2. Apply clang-format 22.1 to all affected C++ files and re-run clang-format before clang-tidy; the current 211 formatting diagnostics prevent clang-tidy from running.
3. Complete the Clang-CL build/test and then rerun MSVC + Core Check and CTest on the exact updated head.
4. Run the new registered-shim raw/zlib DirectStorage integration tests, the helper tests, both Windows compiler configurations, clang-format, clang-tidy, and compatibility docs on the exact updated head.
5. Implement documented XUser/XGameSave named exports against the profile/save backends only after their Windows tests pass; keep offline identity semantics explicit. Review BCPack algorithm/table provenance separately before considering any decoder port.

Update this file on each substantive porting PR with exact commit, CI URL, completed/failed/skipped checks, limitations, and next steps.
