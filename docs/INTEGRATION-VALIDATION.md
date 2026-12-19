# Combined integration validation

**Candidate reviewed:** `integration/all-open-prs-20261219`  
**Candidate source revision before this record:** `65bb1faefd14a20b67b95ba621847b61717d3724`  
**Target:** Windows x64 OpenEra runtime and tests.

This document tracks validation of the combined OpenEra candidate. Testing individual feature revisions is useful, but it does not replace building and testing their combined tree.

## Required gates

1. MSVC build with C++ Core Check enabled.
2. Catch2/CTest suite after the MSVC build.
3. Clang-CL build and CTest suite.
4. Compatibility documentation consistency checks.
5. clang-format across tracked C++ source and test files.
6. clang-tidy against the complete pull-request diff from `main`.

## Current evidence at the start of this gate

- PR #22 is open as a draft and targets `main`.
- The candidate contains 128 commits ahead of `main`, zero behind, and 23 changed files at the reviewed source revision.
- GitHub reported the PR mergeable, but no Actions runs or check-runs were visible for the exact candidate source revision when this record was prepared.
- VexRock's candidate CI validates separately pinned OpenEra commits. Those jobs do not substitute for the combined-tree build and tests.

## Acceptance rule

Do not merge PR #22 on mergeability alone. Record the exact updated PR head, workflow run URL, and each gate's terminal result here after CI completes. Any failure must be diagnosed and fixed on the candidate branch, then re-run against the new exact head.

Passing these Windows checks establishes only the combined Windows build, static-analysis, documentation and unit-test gates. It does not establish FEX/Wine execution, D3D12/VKD3D-Proton compatibility, GameCore title compatibility, or Orange Pi/MI50 hardware qualification. Those remain separate downstream gates.

## 2026-12-19 — Fork Actions enablement

The fork-level GitHub Actions safeguard was blocking all workflows even though the repository's allowed-actions policy permitted them. Repository Actions have now been explicitly enabled through GitHub's Actions tab. The existing allowed-actions policy and workflow permission level were left unchanged.

A fresh update to this pull request is required to emit a new `pull_request` synchronization event. The exact-head run and its individual gate results remain pending until GitHub reports them.

## 2026-12-19 — MSVC unreachable-code diagnostic in LocalSaveStore

- Exact-head run [#50513027500](https://github.com/HelaFaye/OpenEra/actions/runs/50513027500), at `529d0f7956506f3335a7c52208688757d1049d43`, configured successfully with MSVC 19.52 and C++ Core Check enabled, then failed the build on warning C4702 in `EnsureProviderDirectory`.
- The missing-provider-marker guard returned from the first iteration of a directory-iterator loop, making the iterator increment expression unreachable under MSVC analysis. Replaced the loop with a single-entry probe that preserves the intended fail-closed behavior and reports directory iteration errors as I/O errors.
- Added a regression test proving that an unmarked provider directory containing existing data is rejected and not adopted.
- The failed run did not reach CTest. Clang-CL, compatibility-documentation, and static-analysis gates were still queued at the time of diagnosis. The corrected exact-head aggregate run is pending; no combined candidate pass is claimed.
