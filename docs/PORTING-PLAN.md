# OpenEra capability-porting plan

Updated: 2026-12-19 (current review snapshot)

## Goal

Improve OpenEra's Xbox Series X|S GameCore compatibility by adopting reusable engineering methods and independently verified behavior while preserving its general-purpose architecture and strict clean-room policy.

OpenEra is not a title-specific renderer fork. VIctory's game-specific hooks, build identities, renderer assumptions, undocumented runtime mappings, and exceptional data tables stay out unless the same behavior is independently established from an allowed source.

## Contribution and provenance rules

1. CONTRIBUTING.md is authoritative; follow AGENTS.md and keep the README, compatibility matrix, plan, and progress ledger consistent.
2. Every structure, constant, flag, ABI detail, and behavior must be supported by public documentation, an OpenEra-owned observation/probe, or compatible-licensed open source.
3. Do not copy or translate undocumented reverse-engineered GUIDs, interfaces, vtable slots, calling conventions, runtime mappings, or title-specific behavior from VIctory or another compatibility layer.
4. For adapted open-source code, record the exact project, revision, file/path, license, copyright notices, and whether code or facts were used. Treat tables and generated/binary data separately from algorithms.
5. Keep OpenEra-local profile IDs distinct from XUIDs, XUser handles, and service configuration IDs. Local save persistence is not Xbox sign-in or cloud synchronization.
6. Prefer focused PRs and use only the allowed commit prefixes for new work: core, loader, kernel, graphics, app, tests, tooling, and docs. Preserve already-published history; do not rewrite it just to normalize old subjects.
7. Every implementation change needs focused regression coverage and exact-head CI. CI builds and synthetic tests do not establish title compatibility, graphics correctness, or physical-device qualification.
8. This fork has GitHub Issues disabled (has_issues=false). Do not invent issue numbers or present a PR as an issue. Link related PRs and disclose the limitation. The required community announcement for substantial work remains unverified; record a Discord announcement link if one is made.

## Ordered workstreams

### 0. Integrate the existing local profile and save-store foundations

**Status:** Integrated on draft [PR #23](https://github.com/HelaFaye/OpenEra/pull/23), current head `e97f2859b5f2d17671642798dca0f496c44f345d`. The last fully passed feature-head workflow [#50532853940](https://github.com/HelaFaye/OpenEra/actions/runs/50532853940) validated 339/339 tests under MSVC and Clang-CL plus formatting, lint and docs. Intermediate run #50535214101 was cancelled when the branch advanced. Current exact-head run [#50536138034](https://github.com/HelaFaye/OpenEra/actions/runs/50536138034) is in progress; compatibility docs passed, and MSVC + Core Check, Clang-CL and lint were still running at the last check.

- Integrates the OpenEra-local profile catalog and transactional local save-store from focused [PR #8](https://github.com/HelaFaye/OpenEra/pull/8) and [PR #4](https://github.com/HelaFaye/OpenEra/pull/4).
- CMake source/test registration is additive; cross-component coverage checks profile isolation and persistence.
- The selected profile UUID is local to OpenEra. It is not an XUID or XUserHandle.
- The backend does not provide Xbox sign-in, public XUser/XGameSave exports, provider/cloud synchronization, conflict resolution, or production long-path support.

### 1. XUser and XGameSave runtime adapters

**Status:** Blocked pending public contract review and independent OpenEra evidence for any undocumented runtime interface mapping. The local profile/save backend is a prerequisite, not an implementation of these runtime APIs.

- Implement documented XUser operations only where their semantics can be represented honestly by the configured local-user policy.
- Build XGameSave adapters over the profile-scoped transactional store only with explicit local/offline semantics; do not claim provider ownership, cloud synchronization, or cloud conflict resolution.
- Route asynchronous completion through OpenEra's existing XAsync and task-queue facilities.
- Learn any undocumented QueryApiImpl provider/interface shape from OpenEra recording stand-ins and self-authored probes. Do not use mappings from VIctory.
- Keep API coverage at XUser 0/16 and XGameSave 0/13 until the exported runtime functions are implemented and tested.

Public references:
- Microsoft Learn, [User identity and XUser](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/user/player-identity-xuser?view=gdk-2510).
- Microsoft Learn, [XUser API contents](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/xuser_members).
- Microsoft Learn, [XGameSave API overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/game-save/xgamesave?view=gdk-2604).

### 2. DirectStorage completion

**Status:** Partial raw/zlib physical-page destination support is implemented on draft [PR #24](https://github.com/HelaFaye/OpenEra/pull/24), current head `aa939af9e158a6dd07f8f2d8a6e328b71e4219f3`. Exact-head workflow [#50532906329](https://github.com/HelaFaye/OpenEra/actions/runs/50532906329) passed all four jobs on its then-current PR #23 base `f83a3ef...`, including 343/343 tests under both MSVC and Clang-CL. PR #23 has since advanced to `f57b956...`; the current-base comparison is diverged by one commit (PR #24 is 57 commits ahead and one behind), contains the expected seven DirectStorage files, and PR #24 remains based on the older PR #23 head `f83a3ef...`; the current PR #23 branch has since advanced through documentation-only validation updates. The last comparison against PR #23 head `e97f285...` was diverged (57 ahead, 5 behind) with the expected seven-file DirectStorage delta. Recompare before merging and synchronize the newest PR #23 base into PR #24. GitHub's latest metadata has reported `mergeable=true` even while the branches are diverged; do not treat that flag as proof the stack is current. Merge-forward the updated PR #23 base into PR #24 and obtain exact-head CI before review/merge.

- Raw and zlib output can be written to physical-page destinations through OpenEra's PhysicalMemory Reserve/Map/Release abstraction. Ordinary address destinations retain their existing path.
- Microsoft Learn documents the request contract: a destination page array identifies 64-KiB physical pages allocated with XMemAllocatePhysicalPages; DestinationPageOffset is a byte offset into the first 64-KiB page; DestinationIsPhysicalPages selects this representation.
- OpenEra's own XMemAllocatePhysicalPages shim exposes its 64-KiB page handles using its internal first-4-KiB-frame-unit representation (multiples of 16). The DirectStorage path passes those allocator-returned values unchanged to OpenEra's PhysicalMemory mapper, which validates/decodes them. This is an OpenEra implementation detail; do not describe the numeric frame-unit conversion as an independently documented Microsoft ABI rule.
- Focused tests cover cross-page writes, preserved surrounding bytes, invalid/unallocated page handles, insufficient page arrays, offsets, and registered queue-shim raw/zlib requests. In the exact-head run, both MSVC and Clang-CL CTest suites passed 343/343 tests, including all four DirectStorage-specific tests.
- BCPack remains unsupported. Do not import VIctory's exceptional BCPack tables. Any future BCPack algorithm and table/data provenance review must be separate.

Public references:
- Microsoft Learn, [DSTORAGE_REQUEST](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request?view=gdk-2604).
- Microsoft Learn, [DirectStorage overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/console/storage/directstorage/directstorage-overview?view=gdk-2604).
- Microsoft Learn, [DSTORAGE_REQUEST_OPTIONS](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request_options?view=gdk-2604).
- OpenEra-owned implementation: src/Kernel/PhysicalMemory.h/.cpp, src/Kernel/MemoryShims.cpp, and src/Kernel/StorageTransfer.cpp.


## Current stacked-branch synchronization

PR #24's feature code and seven-file diff remain the DirectStorage implementation/test scope, but its last green workflow was run against the earlier PR #23 base `f83a3ef...`. PR #23 now has documentation head `f57b956...`. The current compare reports PR #24 diverged by one commit (57 ahead, one behind) and GitHub reports `mergeable=false`. The next contributor must merge-forward the current PR #23 branch into PR #24 (no force-push/rewrite), verify the diff still contains only the seven DirectStorage files, and rerun all four gates on the resulting exact head.

### 3. XMA2 audio

**Status:** APU allocator/address-mapping foundations exist; streaming decode, host playback, and SHAPE mixing/DSP remain incomplete.

- Review decoder source, embedded tables, and dependencies independently. Verify exact source revision, license, notices, and data provenance before adapting anything.
- Add packet/frame boundary, malformed-stream, channel, and output-ring tests.
- Keep XMA2 decoding distinct from the still-unimplemented SHAPE mixing/DSP pipeline.

### 4. Graphics and memory correctness

**Status:** OpenEra-native RDNA2 translation and memory foundations exist; resource paths and runtime validation remain incomplete.

Priorities:
1. Console descriptor-table decoding and shader resource binding.
2. Texture sampling and tiled-memory shader access.
3. Compute user-SGPR and dispatch state.
4. Graphics blend/depth/cull state.
5. Targeted wave, synchronization, memory-tracking, and submission correctness.

Reuse algorithms and tests only after mapping them onto OpenEra's D3D12 wrappers, resource ownership, GPU-address map, and descriptor abstractions. Do not port title-specific hooks or make AMD-only tuning a general default. The translator work is grounded in AMD public ISA guides and LLVM's public AMDGPU assembler syntax; compilation is not GPU-execution qualification.

### 5. Diagnostics and remaining system services

- Consider deterministic frame capture/replay after OpenEra renders representative frames reliably.
- Expand XPackage, offline networking, GameInput, and remaining system APIs from public behavior or independent observations.
- Keep compatibility reporting synchronized with implemented and tested behavior.

### 6. Separation from SixEra

**Status:** Documented on draft [OpenEra PR #25](https://github.com/HelaFaye/OpenEra/pull/25), with the current boundary handoff at [HANDOFF-SIXERA-BOUNDARY-2026-12-19.md](https://github.com/HelaFaye/OpenEra/blob/docs/sixera-boundary-handoff-20261219/docs/HANDOFF-SIXERA-BOUNDARY-2026-12-19.md).

SixEra is a separate GTA VI-focused implementation targeting full viable VIctory parity on an OpenEra-derived foundation. It does not change OpenEra's original contribution policy. No wholesale merge, cherry-pick, VIctory submodule dependency, undocumented title mapping or exceptional BCPack table is authorized for OpenEra. Any generally useful backport must be independently justified under the original clean-room and licensing rules. The OpenEra fork has GitHub Issues disabled; use focused PRs for tracking rather than instructing contributors to open an issue.

## Exit criteria

A workstream exits only when its public behavior and provenance are documented, code/data licensing has been reviewed, focused tests pass, relevant exact-head CI passes, unsupported behavior remains visible in compatibility docs, and PORTING-PROGRESS.md records verifiable evidence. Passing Windows CI does not establish commercial-title compatibility, FEX/Wine execution, D3D12/GPU correctness, or physical-device qualification.
