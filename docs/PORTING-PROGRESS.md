# OpenEra capability-porting progress

Updated: 2026-12-19

This is the authoritative current status. Earlier duplicate status snapshots have been consolidated; the decision history below retains the engineering rationale needed to continue the work.

## Current pull requests and exact-head evidence

### PR #22 — aggregate integration candidate

- [PR #22](https://github.com/HelaFaye/OpenEra/pull/22), branch integration/all-open-prs-20261219, head e8bfac353779d4bb6e95e1916d9599f379332912, base main.
- Draft and mergeable. Exact-head [workflow #50519210500](https://github.com/HelaFaye/OpenEra/actions/runs/50519210500) passed MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility-doc checks.
- Retain as a frozen integration/CI artifact and reviewer index, not the preferred broad feature merge. Its aggregate clean-room and parser-coverage checklist items remain unchecked until a complete file-level audit is performed.

### PR #23 — OpenEra-local profiles and transactional saves

- [PR #23](https://github.com/HelaFaye/OpenEra/pull/23), branch integration/profile-save-foundations-20261219, feature head dbdffdb4c808fff61e674af027bd408079ef79f3, base main.
- Draft and mergeable. Exact-head [workflow #50531334131](https://github.com/HelaFaye/OpenEra/actions/runs/50531334131) passed all four jobs: MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility documentation.
- Integrates the local persistent profile catalog and transactional local save-store from focused PRs [#8](https://github.com/HelaFaye/OpenEra/pull/8) and [#4](https://github.com/HelaFaye/OpenEra/pull/4). It adds a cross-component test for per-profile data isolation and persistence.
- Boundary: a profile UUID is an OpenEra-local identity, not an XUID or XUserHandle. This branch does not implement Xbox sign-in, public XUser/XGameSave exports, provider/cloud synchronization, conflict resolution, or production long-path support.

### PR #24 — DirectStorage physical-page destinations

- [PR #24](https://github.com/HelaFaye/OpenEra/pull/24), branch feat/dstorage-physical-pages-20261219, feature head ae61ad6fd12f175f9f97a919974647bda698c65b, based on PR #23 head dbdffdb4c808fff61e674af027bd408079ef79f3.
- Draft and mergeable; the stack is cleanly reconciled. Comparing PR #24 against PR #23 yields only the seven DirectStorage implementation/test files.
- Exact-head [workflow #50531426210](https://github.com/HelaFaye/OpenEra/actions/runs/50531426210) passed all four jobs: MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility documentation.
- Both compiler test logs report **343/343 tests passed**. All four focused DirectStorage tests passed in both suites: cross-page write, invalid page-list/offset rejection, raw queue-shim request, and zlib queue-shim request.
- The earlier formatter failure was resolved using the workflow's formatter artifact; the corrections were formatting-only and did not change implementation behavior.
- Boundary: raw and zlib physical-page destinations are implemented; BCPack remains unsupported. No title or hardware compatibility is claimed.

## DirectStorage contract and provenance boundary

Microsoft Learn describes the public request contract as a destination page array identifying 64-KiB physical pages allocated through XMemAllocatePhysicalPages, with a byte offset into the first page; DestinationIsPhysicalPages selects the page-array form. Public references are included in PR #24 and the porting plan.

OpenEra's allocator uses an internal handle representation: its XMemAllocatePhysicalPages shim returns a 64-KiB page handle encoded as the first 4-KiB frame unit (a multiple of 16). DirectStorage passes the returned values unchanged to OpenEra's PhysicalMemory mapper, which decodes them. The multiple-of-16 rule is verified in OpenEra's own source and is not presented as an independently documented Microsoft ABI formula.

BCPack algorithm/data provenance remains separate. No exceptional VIctory BCPack table data is included.

## CONTRIBUTING compliance status

| Requirement | Current assessment |
|---|---|
| Clean-room scope | PR #23/#24 scoped source/docs review found no proprietary SDK headers, leaked source, console binaries, keys, dumps, game assets, or copied BCPack tables. This is not blanket certification of the entire historical aggregate. PR #22's full file-level review remains open. |
| Attribution / Public references | PR #22–#24 have Public references sections. Documentation/API and AMD/LLVM sources are named. OpenEra-owned allocator observations are identified as such; VIctory/Belobug remains a research lead only. |
| Focused review | PR #23 and #24 are separate and ordered. PR #22 remains a larger frozen aggregate validation artifact, not the recommended merge unit. |
| Branch discipline | Work stayed on feature/integration branches; main was not changed. PR #24 is stacked on the current PR #23 feature head. |
| Commit format | Historical commits contain non-allowlisted prefixes such as fix:, refactor:, style:, ci:, and test:. Preserve published history; do not rewrite/force-push. All corrective documentation commits use docs:; future commits must use an allowed subsystem prefix. |
| PR template | PR descriptions use Summary, Reviewer notes, Public references, Testing, and Checklist. The repository PR template now prompts for public references and handles the disabled-issue-tracker case. |
| Issue linking | The fork has has_issues=false; issue creation is disabled. Do not invent issue numbers. Link related PRs and disclose the limitation. |
| Community announcement | No pre-work Discord announcement or issue comment has been independently verified. Do not claim one occurred; record a link if a future announcement is made. |
| Verification | Exact-head Windows CI for PR #22, #23, and #24 passed the four configured gates. Build/test results do not prove game compatibility, FEX/Wine process start, GPU execution, or hardware qualification. |

## Documentation inventory

- CONTRIBUTING.md: source-of-truth policy; read before each new workstream.
- AGENTS.md: repository preservation, provenance, exact-head CI, and disabled-issue-tracker instructions.
- README.md: correctly describes local profiles and partial raw/zlib physical-page support; it states that no commercial titles run yet.
- COMPATIBILITY.md: keeps the local profile/save backend separate from the XUser (0/16) and XGameSave (0/13) API counts; DirectStorage is partial and BCPack unsupported.
- .github/pull_request_template.md: asks for Summary, Reviewer notes, Public references, Testing, and Checklist; handles the disabled issue tracker.
- docs/PORTING-PLAN.md: ordered implementation plan and public provenance.
- docs/PORTING-PROGRESS.md: this authoritative current ledger and engineering decision history.
- docs/HANDOFF-2026-12-19.md: engineering handoff for the next contributor.

## Next actions

1. Keep PRs #22–#24 in draft until maintainer review. Prefer the focused sequence: review/merge PR #23, then update/review/merge stacked PR #24.
2. After PR #23 is merged, verify PR #24's base and exact diff against the resulting main; do not merge the aggregate PR #22 as a substitute.
3. Keep XUser/XGameSave adapters blocked until each public API contract and any undocumented interface behavior has independent evidence.
4. Keep BCPack unsupported until algorithm code, lookup tables, and data provenance are separately reviewed.
5. For future substantial work, announce before implementation through the project's Discord where appropriate and retain a verifiable announcement link.
6. Use only approved new commit subjects: core:, loader:, kernel:, graphics:, app:, tests:, tooling:, or docs:.

## Engineering decision history

### Profile/save integration test fixture

The initial combined Windows profile/save regression hit an IoError while creating a save container. The fixture's nested temporary path could exceed the legacy Windows path limit once the atomic-write temporary suffix was added. The test now uses short fixture components (P/p/Profiles/<uuid>/T/t) to isolate profile persistence from that environmental path-length issue. This is a test-fixture adjustment, not production long-path support.

### Transactional Update move ownership

The first attempted non-throwing move of a map-valued Update was not safe to mark noexcept: MSVC's std::map implementation may allocate during default/move internals. The final implementation owns the staged ChangeMap through std::unique_ptr. The active-update constructor performs the allocation and may throw (caught at the store-lock boundary); move construction/assignment transfer unique ownership without allocating. An inactive/default Update holds a null map, and write/submit paths reject inactive or null-map state. Exact-head Windows CI and clang-tidy passed on the recorded PR #23 head.

### DirectStorage formatting repair

The formatter artifact for the pre-repair PR #24 run identified three formatting differences in tests/StorageTransferTests.cpp. The artifact's normalized content was applied; the final exact-head run then passed formatting, clang-tidy, both Windows build/test jobs, and compatibility docs. The DirectStorage implementation was not behaviorally changed by that repair.
