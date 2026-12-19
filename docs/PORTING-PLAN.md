# OpenEra capability-porting plan

Updated: 2026-12-19

## Goal

Improve OpenEra's Xbox Series X|S GameCore compatibility by selectively porting reusable capabilities and engineering methods from the VIctory workstream, while retaining OpenEra's general-purpose architecture and clean-room requirements.

OpenEra is not to become a title-specific renderer fork. VIctory's game-specific hooks, build identities, and renderer assumptions remain in that project unless a behavior is independently shown to be a general API or hardware-format requirement.

## Contribution and provenance rules

1. `CONTRIBUTING.md` and repository `AGENTS.md` are authoritative. Use only public documentation, OpenEra's own observations, or compatible open-source material with exact attribution and license checks.
2. Every implementation fact—structure, constant, flag, calling convention, and behavior—must have a public reference or independently reproducible OpenEra observation. Keep facts, copied code, and binary/data tables distinct in the provenance record.
3. Do not copy undocumented reverse-engineered runtime GUIDs, interface layouts, vtable slots, calling conventions, or mappings from VIctory or another compatibility layer. Obtain independent evidence with OpenEra's recording stand-ins and self-authored probes.
4. Treat data tables, dictionaries, binary constants, and generated data as separate licensing/provenance items. VIctory's exceptional BCPack tables are not approved for automatic copying.
5. Keep OpenEra-local profile IDs distinct from Xbox XUIDs, XUser handles, and service configuration IDs. Local save persistence is not Xbox sign-in or cloud synchronization.
6. Prefer small, independently reviewable PRs. Preserve published history; use the allowed subsystem commit prefixes for new commits: `core`, `loader`, `kernel`, `graphics`, `app`, `tests`, `tooling`, and `docs`.
7. Every workstream needs focused regression tests and exact-head CI. Builds and synthetic tests do not prove commercial-title compatibility or hardware qualification.
8. This fork has GitHub Issues disabled (`has_issues=false`). Do not invent issue numbers or issue links to satisfy the upstream PR convention; clearly disclose this limitation and use related PR links. Community announcements required by CONTRIBUTING should still be made through the project Discord when appropriate; a completed announcement has not been verified in this handoff.

## Ordered workstreams

### 0. Integrate the existing local profile and save-store foundations

**Status:** Implemented on draft PR #23. Exact-head workflow #50528437466 passed all four gates on head 94e48a0d2f6069d0a3ca714c72f24d60de7393de. Subsequent README/PR-template edits advance the branch; the newest documentation head must pass its own exact-head workflow.

- Combine the existing OpenEra-local profile catalog and transactional save-store changes on a review branch without rewriting the source PR history.
- Keep CMake source/test registration additive and run both feature test suites together.
- Add a cross-component regression proving per-profile save isolation and persistence.
- Preserve the identity boundary: selected profile UUID is OpenEra-local, not an XUID or XUserHandle.
- Do not claim Xbox sign-in, XUser API coverage, provider/cloud synchronization, or long-path support from this backend.

Source work:
- [PR #8 — persistent OpenEra-local profiles](https://github.com/HelaFaye/OpenEra/pull/8), original head `9c88d52a11056ac27f95bb262d3d5a87432d23ef`.
- [PR #4 — transactional local save-store backend](https://github.com/HelaFaye/OpenEra/pull/4), original head `1e96f5e11ca67b4e6504fe74de383ebcdde85016`.
- [PR #23 — profile/save integration](https://github.com/HelaFaye/OpenEra/pull/23), source head `1ea0d2a52764d6ce1aa8752337ce4832f2ee4119` before the current documentation refresh.

Exact source-head validation:
- [Workflow #50527284910](https://github.com/HelaFaye/OpenEra/actions/runs/50527284910) passed all four jobs at `1ea0d2a52764d6ce1aa8752337ce4832f2ee4119): MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility-doc checks.
- The documentation refresh creates a new head; that new head still requires its own workflow run before it can be described as exact-head green.

### 1. XUser and XGameSave runtime adapters

**Status:** Blocked on independent interface evidence; local profile/save backend is a prerequisite, not an implementation of the public runtime APIs.

- Implement documented XUser operations against an explicitly configured local-user policy only where their behavior can be represented honestly.
- Implement documented XGameSave operations using the profile-scoped transactional backend while explicitly excluding Xbox provider ownership, conflict resolution, online synchronization, and cloud behavior until implemented.
- Route asynchronous completion through OpenEra's existing XAsync and task-queue facilities.
- Obtain undocumented `QueryApiImpl` provider/interface and vtable mappings from OpenEra's own logs and self-authored probes. Do not port VIctory's reverse-engineered GUIDs or slot layouts.
- Keep the API matrix accurate: XUser remains 0/16 and XGameSave remains 0/13 until the actual exported runtime functions are implemented and tested.

Public references:
- Microsoft Learn, [User identity and XUser](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/user/player-identity-xuser?view=gdk-2510).
- Microsoft Learn, [XUser API contents](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/xuser/xuser_members).
- Microsoft Learn, [XGameSave API overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/common/game-save/xgamesave?view=gdk-2604).

### 2. DirectStorage completion

**Status:** Partial physical-page destination support is implemented on draft PR #24. The stacked branch has been reconciled to the latest PR #23 base and GitHub reports it mergeable. Its first exact-head run after reconciliation passed both Windows build/test jobs, compatibility docs and clang-tidy; clang-format failed in two test files.

- Preserve OpenEra's existing queue, file-read and zlib paths.
- PR #24 adds raw and zlib-compressed writes to physical-page destinations through OpenEra's existing PhysicalMemory Reserve/Map/Release abstraction.
- The destination page list is read when the submitted request executes; the request byte offset is relative to its first 64-KiB page.
- Microsoft documents the array entries as 64-KiB page numbers. OpenEra internally represents each 64-KiB page using sixteen 4-KiB frame units; the multiple-of-16 check is an OpenEra PhysicalMemory invariant, not a separate documented Microsoft/XMem ABI encoding.
- BCPack remains unsupported. Do not import VIctory's exceptional BCPack table data; review any future algorithm and data provenance separately.
- Tests cover cross-page writes, preserved surrounding bytes, malformed/unallocated page lists, insufficient page arrays, offsets, and queue-shim raw/zlib requests.
- GitHub formatter artifact 17325149620 from workflow 50528527008 confirms that StorageShims.cpp, StorageTransfer.cpp and StorageTransfer.h already match the formatted output; only tests/StorageShimTests.cpp and tests/StorageTransferTests.cpp need formatting-only corrections.

Public references:
- Microsoft Learn, https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request?view=gdk-2604
- Microsoft Learn, https://learn.microsoft.com/en-us/gaming/gdk/docs/features/console/storage/directstorage/directstorage-overview?view=gdk-2604
- Microsoft Learn, https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request_options?view=gdk-2604
- OpenEra's src/Kernel/PhysicalMemory.h/.cpp and src/Kernel/MemoryShims.cpp define the local page/frame representation and allocation/map/free paths.

Exact reconciled-head workflow 50528527008 (head ec02362ab7ad21146ff866202d77c284ac6db488; base PR #23 head 94e48a0d2f6069d0a3ca714c72f24d60de7393de): MSVC + C++ Core Check/CTest passed; Clang-CL/CTest passed; compatibility docs passed; clang-tidy passed; clang-format failed. Apply the two test-file corrections and rerun all gates on the final synchronized head. PR #24 remains draft.

### 3. XMA2 audio

**Status:** APU allocator foundation exists; streaming decode and host playback remain missing.

- Review OpenEra APU address mapping and any candidate decoder as separate components.
- Verify exact source revision, source-code license, embedded tables, dependency licenses, and notices before adapting code.
- Add packet/frame boundary, malformed-stream, channel, and output-ring tests.
- Connect decoded samples to host audio output; keep SHAPE DSP/mixing limitations explicit.

### 4. Graphics and memory correctness

**Status:** Substantial OpenEra infrastructure and shader translation work exists; resource paths and runtime validation remain incomplete.

Priorities:
1. Console descriptor-table decoding and shader resource binding.
2. Texture sampling and tiled-memory shader access.
3. Compute user-SGPR and dispatch state.
4. Graphics blend/depth/cull state.
5. Targeted wave, synchronization, memory-tracking, and submission improvements.

Reuse algorithms and tests only after mapping them onto OpenEra's D3D12 wrappers, resource ownership, GPU-address map, and descriptor abstractions. Do not port title-specific hooks or AMD-only tuning as general defaults. The current AMD RDNA2 translator work is grounded in AMD's public ISA guides and public LLVM assembler syntax; it is not GPU-execution qualification.

### 5. Diagnostics and remaining system services

- Consider deterministic frame capture/replay after OpenEra can reliably render representative frames.
- Expand XPackage, offline networking, GameInput, and remaining system APIs from documented behavior and independent observations.
- Keep compatibility reporting synchronized with actual implementation and tests.

## Exit criteria

A workstream exits only when public behavior and evidence are documented, code/data provenance is reviewed, focused tests pass, relevant exact-head CI passes, unsupported behavior remains visible in compatibility docs, and `PORTING-PROGRESS.md` records exact commit and CI evidence. A passing Windows CI result is not a title compatibility, GPU hardware, or physical-device qualification result.
