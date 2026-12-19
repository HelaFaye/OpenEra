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

**Status:** Implemented on draft PR #23. Exact-head workflow [#50530344771](https://github.com/HelaFaye/OpenEra/actions/runs/50530344771) passed all four jobs on head `9fb0c1caa112cb5ed6200eb5183036acab2bcc22`: MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility docs. This commit only refreshes status/handoff documentation; its resulting head requires its own workflow.

- OpenEra-local profile catalog and transactional save-store are integrated on the review branch without rewriting source PR history.
- CMake source/test registration is additive; a cross-component regression covers per-profile save isolation and persistence.
- The selected profile UUID is OpenEra-local, not an XUID or XUserHandle.
- This backend does not provide Xbox sign-in, public XUser/XGameSave exports, provider/cloud synchronization, or long-path support.

Source work: [PR #8](https://github.com/HelaFaye/OpenEra/pull/8), [PR #4](https://github.com/HelaFaye/OpenEra/pull/4), and [PR #23](https://github.com/HelaFaye/OpenEra/pull/23).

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

**Status:** Partial raw/zlib physical-page destination support is implemented on draft PR #24. The stack is cleanly reconciled to PR #23; GitHub reports PR #24 mergeable.

- PR #24 writes raw and zlib output to physical-page destinations through OpenEra's PhysicalMemory Reserve/Map/Release abstraction.
- The destination page list is read when the submitted request executes; the byte offset is relative to its first 64-KiB page.
- Microsoft documents the request page-array entries as 64-KiB page numbers. OpenEra internally represents each 64-KiB page using sixteen 4-KiB frame units; the multiple-of-16 check is an OpenEra allocator invariant, not a separately documented Microsoft/XMem ABI encoding.
- BCPack remains unsupported. Do not import VIctory's exceptional BCPack tables; review algorithm code and data provenance separately.
- Tests cover cross-page writes, preserved surrounding bytes, invalid/unallocated page lists, insufficient page arrays, offsets, and registered queue-shim raw/zlib requests.

Public references:
- Microsoft Learn, [DSTORAGE_REQUEST](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request?view=gdk-2604).
- Microsoft Learn, [DirectStorage overview](https://learn.microsoft.com/en-us/gaming/gdk/docs/features/console/storage/directstorage/directstorage-overview?view=gdk-2604).
- Microsoft Learn, [DSTORAGE_REQUEST_OPTIONS](https://learn.microsoft.com/en-us/gaming/gdk/docs/reference/system/dstorage/structs/dstorage_request_options?view=gdk-2604).
- OpenEra `src/Kernel/PhysicalMemory.h/.cpp` and `src/Kernel/MemoryShims.cpp` define the local page/frame representation and allocate/map/free paths.

Exact pre-format-repair workflow [#50530382576](https://github.com/HelaFaye/OpenEra/actions/runs/50530382576) on head `3e55006b8053b1b6f96d8bdc2424f8bc2385dd9c`: MSVC + C++ Core Check/CTest passed; Clang-CL/CTest passed; compatibility docs passed; clang-tidy passed; clang-format failed. Inspection of artifact [17326209784](https://github.com/HelaFaye/OpenEra/actions/runs/50530382576/artifacts/17326209784) identified three formatting differences in `tests/StorageTransferTests.cpp` (misaligned-page check wrapping, unknown-page initializer wrapping, and unknown-page check wrapping). The exact artifact output is applied in the follow-up branch commit; require all four gates on the new head.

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
