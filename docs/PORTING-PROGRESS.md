# OpenEra capability-porting progress

Updated: 2026-12-19 (exact-head snapshot verified)

This is the authoritative current status for the active OpenEra workstream. Historical debugging and engineering decisions are retained below; do not treat superseded runs as validation of newer revisions.

## Current pull requests and exact-head evidence

### PR #22 — aggregate integration candidate

- [PR #22](https://github.com/HelaFaye/OpenEra/pull/22), branch `integration/all-open-prs-20261219`, head `e8bfac353779d4bb6e95e1916d9599f379332912`, base `main`.
- Open, draft and mergeable. Exact-head [workflow #50519210500](https://github.com/HelaFaye/OpenEra/actions/runs/50519210500) passed all four configured jobs: MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility documentation.
- Retain as a frozen aggregate validation/reviewer index, not the preferred merge unit. The complete file-level provenance review and parser/binary-structure test inventory remain incomplete; a green aggregate CI run is not blanket clean-room certification.

### PR #23 — OpenEra-local profiles and transactional saves

- [PR #23](https://github.com/HelaFaye/OpenEra/pull/23), branch `integration/profile-save-foundations-20261219`, current exact-head target `f83a3efeb83c689051057b34b00fd64e198e2305), base `main`.
- Open, draft and mergeable. Exact-head [workflow #50532853940](https://github.com/HelaFaye/OpenEra/actions/runs/50532853940) passed all four jobs. MSVC + C++ Core Check/CTest and Clang-CL/CTest each passed **339/339 tests**; clang-format, clang-tidy and compatibility documentation also passed.
- Integrates the OpenEra-local persistent profile catalog and transactional save store from focused PRs [#4](https://github.com/HelaFaye/OpenEra/pull/4) and [#8](https://github.com/HelaFaye/OpenEra/pull/8), including cross-component isolation/persistence coverage.
- Boundary: the profile UUID is OpenEra-local, not an XUID or XUserHandle. No Xbox sign-in, authenticated identity, public XUser/XGameSave export implementation, provider/cloud sync, conflict resolution or production long-path support is claimed.

### PR #24 — DirectStorage physical-page destinations

- [PR #24](https://github.com/HelaFaye/OpenEra/pull/24), branch `feat/dstorage-physical-pages-20261219`, current exact-head target `aa939af9e158a6dd07f8f2d8a6e328b71e4219f3`, stacked on PR #23 head `f83a3efeb83c689051057b34b00fd64e198e2305`.
- Open, draft and mergeable. Exact-head [workflow #50532906329](https://github.com/HelaFaye/OpenEra/actions/runs/50532906329) passed all four jobs. MSVC + C++ Core Check/CTest and Clang-CL/CTest each passed **343/343 tests**; clang-format, clang-tidy and compatibility documentation also passed.
- The four DirectStorage-specific tests passed in both compiler suites: cross-page physical destination writes, invalid page-list/offset rejection, raw queue-shim request completion, and zlib queue-shim request completion.
- The earlier formatting failure in `StorageTransfer.cpp`, `StorageTransfer.h`, `StorageShimTests.cpp` and `StorageTransferTests.cpp` was resolved. The current exact-head formatter job is green; do not keep the old failure as a current blocker.
- Scope: raw and zlib physical-page destinations through OpenEra's `PhysicalMemory` abstraction. BCPack remains unsupported. No title/hardware behavior is claimed.

### PR #25 — SixEra boundary handoff

- [PR #25](https://github.com/HelaFaye/OpenEra/pull/25), branch `docs/sixera-boundary-handoff-20261219`, updated head `f3e69dc3108f1fafbab01e305b1d8a23187b16e4`, base `main`.
- Open, draft and mergeable. This is documentation-only and leaves `CONTRIBUTING.md`, runtime source, and OpenEra dependencies unchanged.
- Previous exact-head workflow [#50530863873](https://github.com/HelaFaye/OpenEra/actions/runs/50530863873) passed all four jobs on the prior document revision `28255ca0e96d3265b65d918ccb9c0f27cc5437e7`. The updated head requires a new exact-head run; do not mark the update verified until it completes.

## DirectStorage contract and provenance boundary

Microsoft Learn describes the public request contract as a destination array identifying 64-KiB physical pages allocated through `XMemAllocatePhysicalPages`, with a byte offset into the first page; `DestinationIsPhysicalPages` selects the page-array form. Public links are included in PR #24 and the plan.

OpenEra's own allocator uses an internal page-handle representation: the XMem shim returns 64-KiB page handles encoded as the first 4-KiB frame unit (a multiple of 16). DirectStorage passes allocator-returned values unchanged to OpenEra's `PhysicalMemory` mapper, which validates/decodes them. This is an OpenEra implementation invariant, not a separately documented Microsoft ABI formula.

BCPack algorithm and table provenance remain separate. No exceptional VIctory BCPack table data is included. Keep BCPack unsupported pending independent algorithm, data and licensing review.

## CONTRIBUTING compliance status

| Requirement | Current assessment |
|---|---|
| Clean-room scope | Scoped review of PR #23/#24 found no proprietary SDK headers, leaked source, console binaries, keys, dumps, game assets or copied BCPack tables. This is not blanket certification of PR #22's full aggregate/history; its complete file-level audit remains open. |
| Source attribution | PRs #22–#24 contain Public references sections. Microsoft Learn, AMD ISA and LLVM assembler references are identified; OpenEra allocator facts are labeled as local implementation behavior. SixEra/VIctory is not an OpenEra code source. |
| Focused contributions | PR #23 and #24 are distinct, reviewable scopes. PR #22 remains a frozen combined-tree validation artifact, not a broad feature merge. |
| Branch discipline | `main` remains at `4512c123b1c4330e91daa361ebd2cc5c04b63573`; no work in this compliance pass changes it. PR #24 is stacked on PR #23. |
| Commit format | Historical commits contain nonconforming prefixes (`fix:`, `refactor:`, `style:`, `ci:`, `test:`). Preserve published history; no rewrite/force-push. New commits use only approved subsystem prefixes. |
| PR template | The current template asks for Summary, Reviewer notes, Public references, Testing and Checklist. PR #22–#25 bodies should retain those sections; older PR bodies have been aligned. |
| Issue linkage | GitHub Issues are disabled (`has_issues=false`). Do not invent issue numbers or instruct contributors to open an issue. Link related PRs; use a focused PR as the review/tracking unit. |
| Community announcement | No verifiable pre-work Discord announcement was found. Do not claim one occurred; announce before the next substantial OpenEra workstream and retain a link where available. |
| Verification | Exact-head Windows CI for PR #22, #23 and #24 passed all four configured jobs. PR #25's previous revision passed; its updated head needs revalidation. CI does not prove game compatibility, FEX/Wine execution, GPU correctness or hardware qualification. |
| SixEra boundary | Documented separately in PR #25. SixEra's VIctory source pin, GTA-specific behavior and native ports are not OpenEra dependencies or blanket-approved backports. Any backport must pass OpenEra's original policy independently. |

## Documentation inventory

- `CONTRIBUTING.md`: authoritative source-of-truth policy; unchanged.
- `AGENTS.md`: repository-preservation, provenance, exact-head CI and disabled-issue-tracker instructions.
- `README.md`: describes OpenEra's local profile/save limits and partial raw/zlib physical-page support; no title compatibility claim.
- `COMPATIBILITY.md`: distinguishes local profile/save foundations from XUser (0/16) and XGameSave (0/13); BCPack unsupported.
- `.github/pull_request_template.md`: asks for required sections and Public references; explains related-PR tracking when issue tracker is disabled.
- `docs/PORTING-PLAN.md`: ordered technical plan, source provenance and SixEra separation.
- `docs/PORTING-PROGRESS.md`: this exact-head ledger and historical engineering decisions.
- `docs/HANDOFF-2026-12-19.md`: current engineering handoff.
- [SixEra boundary handoff, PR #25](https://github.com/HelaFaye/OpenEra/pull/25): separate-project and backport rules.

## Next actions

1. Keep PRs #22–#25 draft until maintainer review; no PR is authorized to merge merely because it is mergeable or CI-green.
2. Review/merge the focused profile/save contribution PR #23 first, then reconcile PR #24 onto the resulting `main`, verify its diff and run exact-head CI again.
3. Review PR #25 as an independent documentation-only change. Keep its policy boundary; it must not add a SixEra submodule or runtime dependency.
4. Do not merge PR #22 as a substitute for focused feature review. Complete its aggregate file-level provenance and parser/test checklist before considering any subset from it.
5. Keep XUser/XGameSave runtime adapters blocked until public contract and independent OpenEra evidence support each behavior. Keep BCPack unsupported until algorithm, table and data rights are separately resolved.
6. Before any new substantial OpenEra work, make a verifiable Discord announcement where appropriate. Since Issues are disabled, use focused PRs for engineering tracking.
7. Use only `core:`, `loader:`, `kernel:`, `graphics:`, `app:`, `tests:`, `tooling:` or `docs:` commit prefixes. Preserve all published history.

## SixEra separation snapshot

SixEra is a distinct GTA VI-focused port targeting full viable VIctory feature parity. Its current implementation inventory is tracked in the [SixEra parity matrix](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/VICTORY-FEATURE-PARITY.md) and [SixEra handoff](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/HANDOFF-2026-12-19.md).

- SixEra PR #1 (foundation/source pin/parity plan): head `b352af5da2042cfb4a2724dc65c1d71c6806b0a6`, [run #50534352034](https://github.com/HelaFaye/SixEra/actions/runs/50534352034), all four jobs passed.
- SixEra PR #2 (atomic descriptor dirty-slot set): head `554a9948f2740594c6e01b689a8be1b2d314e88f`, [run #50532841793](https://github.com/HelaFaye/SixEra/actions/runs/50532841793), all four jobs passed.
- SixEra PR #3 (generation-keyed descriptor records and 16,384 striped locks): head `3495633fc40acd235141db044571499626d8696d`, [run #50533414407](https://github.com/HelaFaye/SixEra/actions/runs/50533414407), all four jobs passed.
- These are host-CI-verified foundations, not a complete descriptor mirror. Runtime D3D12 heap creation, writes/copies, draw-time synchronization and resource lifetime wiring remain outstanding. No GTA VI boot, rendering correctness or measured optimization is established.
- Belobug source handoff PR #9 remains private and requires authorized access. Its latest observed run [#50534044666](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/actions/runs/50534044666) and two prior runs fail Default tests, Diagnostics tests, Clippy and `check`; log retrieval was unavailable, so cause is unknown. The source maintainers must inspect before merging.
- The Belobug handoff identifies its BCPack table as outside its repository licence. Do not redistribute or link it into SixEra without separate permission or a lawful replacement; OpenEra's BCPack remains unsupported regardless.

## Engineering decision history

### Profile/save integration test fixture

The initial combined Windows profile/save regression hit an IoError while creating a save container. The fixture's nested temporary path could exceed the legacy Windows path limit once the atomic-write temporary suffix was added. The test now uses short fixture components (P/p/Profiles/<uuid>/T/t) to isolate profile persistence from that environmental path-length issue. This is a test-fixture adjustment, not production long-path support.

### Transactional Update move ownership

The first attempted non-throwing move of a map-valued Update was not safe to mark noexcept: MSVC's std::map implementation may allocate during default/move internals. The final implementation owns the staged ChangeMap through std::unique_ptr. The active-update constructor performs the allocation and may throw (caught at the store-lock boundary); move construction/assignment transfer unique ownership without allocating. An inactive/default Update holds a null map, and write/submit paths reject inactive or null-map state. Exact-head Windows CI and clang-tidy passed on the recorded PR #23 head.

### DirectStorage formatting repair

The formatter artifact for the pre-repair PR #24 run identified three formatting differences in tests/StorageTransferTests.cpp. The artifact's normalized content was applied; the final exact-head run then passed formatting, clang-tidy, both Windows build/test jobs, and compatibility docs. The DirectStorage implementation was not behaviorally changed by that repair.
