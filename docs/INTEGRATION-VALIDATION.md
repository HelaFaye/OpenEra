# Combined integration validation

**Candidate reviewed:** `integration/all-open-prs-20261219`  
**Current candidate source revision:** `0578f5d1176656cc348f9cba109fa20d31a4ee44`  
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
- The current draft PR #22 contains 133 commits ahead of `main`, zero behind, and 24 changed files at the current head.
- Repository Actions were explicitly enabled. Exact-head PR runs are now being recorded below; runs on earlier heads do not qualify later source revisions.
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


## 2026-12-19 — GFX10 LDS atomic destination-operand correction

- Reviewed the AMD RDNA 2 ISA reference (12.13, LDS/GDS instructions) alongside LLVM 22's GFX10/GFX1030 assembler syntax. The reference says that `RTN` mnemonics return the prior memory value, but some individual base-opcode pseudocode rows also use `RETURN_DATA`; those statements conflict.
- LLVM's GFX10 assembler grammar exposes a `vdst` operand only on the `*_rtn_*` variants for `DS_SUB`, `DS_RSUB`, `DS_INC/DEC`, `DS_MSKOR`, `DS_CMPST`, and other generic atomics. The translator now follows that operand grammar: base forms update memory without publishing a VGPR result; `_rtn` forms publish the old value.
- Added paired positive/negative regression checks for destination writes across SUB, RSUB, INC/DEC, MSKOR, CMPST, and the generic ADD atomic path.
- References: [AMD RDNA 2 ISA Reference Guide, §12.13](https://www.amd.com/content/dam/amd/en/documents/radeon-tech-docs/instruction-set-architectures/rdna2-shader-instruction-set-architecture.pdf); [LLVM 22 GFX10 assembler syntax](https://rocmdocs.amd.com/projects/llvm-project/en/latest/LLVM/llvm/html/AMDGPU/AMDGPUAsmGFX1030.html). This review uses public documentation only; no external implementation code was copied.
- Aggregate CI [#50513669661](https://github.com/HelaFaye/OpenEra/actions/runs/50513669661) on the prior formatted head `a70adbc9a7102c4b1cacf2f3f44c8deecdd37802` was queued/starting while the correction was prepared. It is not cancelled; this follow-up requires exact-head validation.


## 2026-12-19 — Combined candidate MSVC and Clang-CL corrections

- Run [#50513027500](https://github.com/HelaFaye/OpenEra/actions/runs/50513027500), head `529d0f7956506f3335a7c52208688757d1049d43`, completed compatibility documentation successfully. MSVC + C++ Core Check configured successfully but failed on C4702 in the provider-directory scan. Clang-CL configured successfully but failed on `Manifest empty` due to `-Wmissing-designated-field-initializers` for `Blobs`. Neither compiler job reached CTest.
- The C4702 control-flow fix and regression test were committed in `a70adbc9a7102c4b1cacf2f3f44c8deecdd37802`.
- The subsequent public-ISA/LLVM syntax review commit `c3d34e33aef9ee656981df2ceb6b56d99b1b41a5` corrected LDS atomic destination writes so only `*_rtn_*` variants publish VDST, and strengthened paired positive/negative tests. This is the combined candidate's current revision before the explicit map-initializer correction.
- The map now has an explicit `.Blobs = {}` designated initializer. This is a warning-as-error compatibility correction with no intended persistence semantic change; the default map is empty for a newly created container manifest.
- Exact-head run [#50514228902](https://github.com/HelaFaye/OpenEra/actions/runs/50514228902) on `c3d34e33aef9ee656981df2ceb6b56d99b1b41a5` was queued and is superseded by the new commit because the Clang-CL failure is known. The a70 PR event run [#50513669661](https://github.com/HelaFaye/OpenEra/actions/runs/50513669661) was automatically cancelled after the integration branch advanced; its compatibility-doc job passed, but it provides no completed compiler gate.
- A new exact-head aggregate run is required for the corrected revision. No combined build/test pass is claimed.


## 2026-12-19 — Clang-Tidy diagnostics and source corrections

- The clang-tidy job in [run #50513027500](https://github.com/HelaFaye/OpenEra/actions/runs/50513027500), at `529d0f7956506f3335a7c52208688757d1049d43`, failed with warnings-as-errors across the combined candidate. Findings covered an incorrectly `noexcept` shader-cache constructor, nested conditional selection in the LDS translator, forwarding-reference invocation and const-correctness in profile/save locking, unnecessary path moves/value copies, non-const file-size casts, math-parenthesis clarity, nested conditional flow, best-effort cleanup with an empty catch, redundant `inline` on static constexpr members, unnamed move parameters, memory-registry initialization inside a noexcept boundary, and a BOOL-to-bool conversion.
- The same log identified two test constants with incorrect constexpr naming. These were local naming issues, not path-validation behavior.
- Corrective source edits remove false `noexcept` promises where standard-library members may allocate, make forwarding/cv semantics explicit, preserve path values without ineffective moves, report best-effort cleanup failures through debugger output, and retain explicit boolean checks for Win32 APIs. Test names and the translator conditional are clarified.
- The explicit `.Blobs = {}` map initializer was added separately in `f15543036b4a47299fbb46667b97d756a177e121`; this lint correction set is being committed on top of that exact head.
- The run did not produce a passing lint gate. Re-run clang-format, clang-tidy, MSVC/Core Check and Clang-CL on the resulting commit before acceptance.


## 2026-12-19 — LDS subword mask output and RTN-only return assertions

- The completed VexRock exact-head Windows run [#50514525764](https://github.com/HelaFaye/VexRock/actions/runs/50514525764), which built OpenEra candidate `f15543036b4a47299fbb46667b97d756a177e121`, passed 360 of 362 CTest tests. Two failures were translator-string assertions, not runtime-on-GPU tests.
- The subword-store code emitted equivalent decimal masks (`255u` / `65535u`) while the narrow-read regression expected the hexadecimal tokens `0xFFu` / `0xFFFFu`. The translator now formats the masks as explicit hexadecimal string tokens, and both regression cases assert that spelling consistently. The atomic masked-update logic itself is unchanged.
- The reverse-subtract/increment/decrement case expected destination writes on the base LDS opcodes as well as the RTN forms. The GFX10 operand correction establishes that only `*_rtn_*` variants carry VDST; the test now asserts that base forms do not write a destination and that RTN forms do. Reverse-subtract output is parenthesized explicitly.
- The exact-head OpenEra run [#50514988525](https://github.com/HelaFaye/OpenEra/actions/runs/50514988525) failed its formatting gate before clang-tidy ran. The reported formatting violations in the save-store implementation and LDS translator tests are corrected in this follow-up; clang-format, clang-tidy, MSVC/Core Check and Clang-CL require a fresh exact-head run.
- No GPU execution, MI50, Orange Pi, D3D12, VKD3D-Proton or GameCore title qualification is implied by these host-side CTest results.


## 2026-12-19 — No-throw save update moves and C++ Core Check

- Exact-head OpenEra run [#50515842706](https://github.com/HelaFaye/OpenEra/actions/runs/50515842706), candidate `c29dd2577424c71ccd247fcbdb7d2b7874b7b1a5`, reached clang-tidy and MSVC compilation. Clang-Tidy reported that `LocalSaveStore::Update` move construction/assignment must be non-throwing while moving its embedded `std::map` may allocate on the MSVC standard library. MSVC C++ Core Check independently emitted C26439 for the same move constructor. Clang-Tidy also flagged the qualified `auto` declaration in `MemoryShims.cpp`.
- Changed the update's change-set storage to a lazily allocated `std::unique_ptr<std::map<...>>`. The default Update now owns no map until a write/delete is staged, while its move operations transfer only noexcept-movable ownership handles and are explicitly `noexcept`. CommitUpdate treats a null change-set as empty. Submit/Abort release the pending set without changing commit semantics.
- Added move-construction and move-assignment regression coverage, including verification that the destination update's old uncommitted work is aborted and only the transferred update is committed.
- Corrected the memory-shim pointer declaration to `auto* address`.
- The previous run did not reach CTest. The new exact-head run must pass clang-format, clang-tidy, MSVC + C++ Core Check + CTest, Clang-CL + CTest, and compatibility-doc checks before the combined candidate is accepted.


## 2026-12-19 — Exact-head save update and LDS assertion corrections

- PR #22 exact-head run [#50517235374](https://github.com/HelaFaye/OpenEra/actions/runs/50517235374), head `360b8a41bd63a3e633e8ffb0782e08a92c7febde`, passed compatibility documentation and clang-format/clang-tidy. MSVC + C++ Core Check stopped on C26440 for the private `Update(shared_ptr, string, revision)` constructor; its members are moved using non-throwing ownership/string operations, so the declaration and definition now explicitly guarantee `noexcept`.
- Clang-CL completed the 363-test suite with two failed assertions. The move-assignment case expected the update transaction to change its bound save-container identity. A move transfers the complete transaction, including its original container identity; the test now asserts that the staged blob is committed to the source transaction's original container and that the destination object's prior staged data is discarded.
- The LDS counter test expected `uint next = v2 - seen;`, while the translator's explicit-parentheses output is `uint next = (v2 - seen);`. The assertion now matches the emitted code; no atomic algorithm or opcode semantics are changed.
- Exact-head Windows build/tests and static analysis must be rerun after these changes. No FEX/Wine, Vulkan, D3D12, GameCore title, or hardware qualification is claimed.


## 2026-12-19 — Move constructor signature and regression expectations

- The follow-up commit `0578f5d1176656cc348f9cba109fa20d31a4ee44` corrected the private Update constructor to be explicitly non-throwing, fixed the move-assignment test to preserve the transaction's original container identity, and updated the LDS reverse-subtract expectation to the actual parenthesized output.
- A final declaration check caught that the first generated header edit put `noexcept` inside the final parameter declaration. This was corrected in a separate forward-only commit before treating the candidate as buildable or updating downstream pins.
- Exact-head CI for the corrected declaration is required; no pass is claimed for the intermediate commit.


## Exact-head Windows validation result — 2026-12-19

- Aggregate PR #22 source head tested: `360b8a41bd63a3e633e8ffb0782e08a92c7febde` (GitHub PR merge test checkout: `078c453660d7b04c42b456843091f04673ce737b`). Workflow run: `50517235374`.
- Compatibility-doc and clang-format/clang-tidy jobs passed.
- MSVC + C++ Core Check configured successfully and compiled most targets, then stopped on C26440 for the private move-taking `LocalSaveStore::Update` constructor. The constructor only moves `shared_ptr` and `std::string`; the declaration and definition are now explicitly `noexcept`.
- Clang-CL built and ran 363 tests; 361 passed and two assertions failed. The ownership test expected the moved transaction to change containers, contrary to move semantics; expectations now follow the moved transaction's original container. The DS counter regression expected unparenthesized generated HLSL; the assertion now matches the translator's parenthesized subtraction expression. The checks for return-only VDST writes passed.
- These corrections are on the updated candidate branch. A new exact-head CI result is required; no merge is authorized by this record.


## 2026-12-19 — Duplicate exception specification correction

- The follow-up head `7bd6b543f59daa315edca238f5f23e4b3733c11d` accidentally duplicated the `noexcept` token on the private `LocalSaveStore::Update` constructor definition while the declaration had a single valid exception specification.
- Clang-CL exact-head run [#50518862041](https://github.com/HelaFaye/OpenEra/actions/runs/50518862041) stopped during compilation at this syntax error. The MSVC and clang-tidy jobs were still running at the time and are left intact.
- Removed the duplicate token only. The declaration and definition each now have exactly one `noexcept`; a fresh exact-head CI run is required.
