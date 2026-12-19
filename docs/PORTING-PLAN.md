# OpenEra capability-porting plan

Updated: 2026-12-19

## Goal

Improve OpenEra's Xbox Series X|S GameCore compatibility by selectively porting reusable capabilities and engineering methods from the VIctory workstream, while retaining OpenEra's general-purpose architecture and clean-room requirements.

OpenEra is not to become a title-specific renderer fork. VIctory's game-specific hooks, build identities, and renderer assumptions remain in that project unless a behavior is independently shown to be a general API or hardware-format requirement.

## Porting rules

1. OpenEra's CONTRIBUTING.md and AGENTS.md govern all work.
2. Source code may be adapted only from GPL-3.0-compatible sources, with exact source commit/path and required notices retained.
3. Do not copy undocumented reverse-engineered runtime GUIDs, interface layouts, vtable slots, calling conventions, or mappings from VIctory or another compatibility layer. Obtain independent evidence with OpenEra's own recordings and self-authored probes.
4. Treat data tables, dictionaries, binary constants, and generated data as separate licensing/provenance items. VIctory's BCPack tables are explicitly exceptional and are not approved for automatic copying.
5. Keep OpenEra-local profile IDs distinct from Xbox XUIDs and XUser handles. Local saves are not Xbox cloud saves.
6. Every capability needs focused regression tests and exact-head CI. Builds and synthetic tests do not prove commercial-title compatibility or hardware qualification.

## Ordered workstreams

### 0. Integrate the existing local profile and save-store foundations
Status: implemented on draft PR #23; awaiting Windows CI and review.

- Combine the existing OpenEra-local profile catalog and transactional save-store changes on a review branch without merging either draft PR.
- Keep CMake source/test registration additive and run both feature test suites together.
- Add a cross-component regression proving per-profile save isolation and persistence.
- Preserve the identity boundary: selected profile UUID is OpenEra-local, not an XUID.
- Do not rewrite either source PR's history.

Source work already under review:
- OpenEra PR #8: feat/local-profile-store-20261218, head 9c88d52a11056ac27f95bb262d3d5a87432d23ef.
- OpenEra PR #4: feat/local-profile-save-store-20261218, head 1e96f5e11ca67b4e6504fe74de383ebcdde85016.

### 1. XUser and XGameSave runtime adapters
Status: blocked on independent interface evidence; backend integration is prerequisite.

- Implement documented XUser operations against an explicitly configured local-user policy.
- Implement documented XGameSave operations using the profile-scoped transactional backend.
- Route asynchronous completion through OpenEra's existing XAsync and task-queue facilities.
- Obtain undocumented QueryApiImpl provider/interface and vtable mapping from OpenEra's own logs and self-authored probes. Do not port VIctory's reverse-engineered GUIDs or slot layouts.
- Report offline behavior accurately; do not represent local profiles as Xbox sign-in or local saves as cloud sync.

### 2. DirectStorage completion
Status: physical-page destination support is implemented on stacked draft PR #24; updated profile/save base and exact-head Windows validation remain outstanding.

- Preserve OpenEra's current queue, file-read, and zlib implementation.
- PR #24 adds raw and zlib-compressed writes to physical-page destinations through OpenEra's PhysicalMemory Reserve/Map/Release abstraction. The page list is snapshotted when the submitted request executes; the destination offset is within its first 64 KiB page.
- Keep BCPack requests explicitly unsupported until algorithm code and VIctory's exceptional table data have separate provenance/license reviews. No table import is approved by this plan.
- PR #24 adds focused physical-page destination tests for a cross-page write, preserved surrounding bytes, malformed page lists, and offset validation.
- PR #24 now also adds shim-level raw and zlib physical-page regressions. They use the registered XCRDAPI factory, enqueue a memory-source request and status marker, submit the queue, wait for completion, and verify the resulting cross-page bytes.
- Exact-head Windows CI and CTest remain the acceptance gate; adding the tests is not evidence that they have passed.
- Adopt a shared scheduler/priority implementation only after semantics are grounded and measured.

### 3. XMA2 audio
Status: APU allocator foundation exists; streaming decode remains missing.

- Review OpenEra APU address mapping and VIctory's XMA2 decoder as separate components.
- Verify source code license and embedded tables/notices before adapting.
- Add packet/frame boundary, malformed-stream, channel, and output-ring tests.
- Connect decoded samples to host audio output; keep SHAPE DSP/mixing limitations explicit.

### 4. Graphics and memory correctness
Status: substantial OpenEra infrastructure exists; shader/resource paths remain incomplete.

Priorities:
1. Console descriptor-table decoding and shader resource binding.
2. Texture sampling and tiled-memory shader access.
3. Compute user-SGPR and dispatch state.
4. Graphics blend/depth/cull state.
5. Targeted wave, synchronization, memory-tracking, and submission improvements.

Reuse algorithms and tests only after mapping them onto OpenEra's D3D12 wrappers, resource ownership, GPU-address map, and descriptor abstractions. Do not port title-specific hooks or AMD-only tuning as general defaults.

### 5. Diagnostics and remaining system services

- Consider deterministic frame capture/replay after OpenEra can reliably render representative frames.
- Expand XPackage, offline networking, GameInput, and remaining system APIs from documented behavior and independent observations.
- Keep compatibility reporting synchronized with actual implementation and tests.

## Exit criteria

A workstream exits only when public behavior and evidence are documented, code/data provenance is reviewed, focused tests pass, relevant exact-head CI passes, unsupported behavior remains visible in compatibility docs, and PORTING-PROGRESS.md records exact commit and CI evidence.
