# OpenEra capability-porting progress

Updated: 2026-12-19

## Source snapshots reviewed

- OpenEra main: 4512c123b1c4330e91daa361ebd2cc5c04b63573.
- VIctory comparison source in HelaFaye/Belobug-HUD-Audit-Handoff: 8f27949d74de1da2caf8aa597fdcd328b85ea906.
- OpenEra PR #4 transactional save store: 1e96f5e11ca67b4e6504fe74de383ebcdde85016, draft and mergeable at review time.
- OpenEra PR #8 persistent local profiles: 9c88d52a11056ac27f95bb262d3d5a87432d23ef, draft and mergeable at review time.
- OpenEra PR #16 RDNA2 masked LDS OR work is separate and remains outside this porting integration.

PR #4 and PR #8 both target the same observed main base and both change src/Kernel/CMakeLists.txt and tests/CMakeLists.txt. Neither original PR is merged or rewritten by this work.

## Baseline findings

| Capability | OpenEra baseline | Porting assessment |
|---|---|---|
| Local profile catalog | PR #8 adds persistent UUID-v4 OpenEra-local profiles with explicit selection. | Integrate and test profile-scoped storage; do not equate UUID with XUID. |
| Transactional local saves | PR #4 adds content-addressed blobs, versioned manifests, quotas, revisions, locking, and recovery. | Integrate with selected profiles, then build an API adapter from independently supported evidence. |
| XUser / XGameSave | Compatibility matrix reports 0/16 and 0/13 public functions implemented. | Backend integration is not the Xbox-facing API layer; independent runtime mapping evidence is still required. |
| DirectStorage | Existing StorageShims.cpp implements queues, file reads, and zlib; BCPack and physical-page destinations are reported unsupported in code. | Highest-priority follow-up after profile/save foundation. |
| Audio | Existing AudioShims.cpp implements APU allocation/address mapping and partial SHAPE setup; audio processing is not complete. | XMA2 decoder is a port candidate; full SHAPE mixing/DSP remains out of scope for this step. |
| Texture layout | TextureLayout.cpp and TextureComputer.cpp already calculate RDNA2 layouts. | Focus on descriptor/resource flow and shader sampling, not duplicating layout code. |
| Shader / GPU | Native RDNA2-to-DXIL pipeline and unified-memory foundations exist; several resource, texture, and pipeline-state paths remain incomplete. | Longer-term, correctness-first workstream. |

## Work started in this integration

- Combine the two reviewed backend changes on a separate integration branch using their exact source heads as parents; original PR branches remain untouched.
- Combine both kernel and test CMake source lists.
- Add a cross-component regression proving saves are isolated by OpenEra-local profile ID and persist when the original profile is selected again.
- Add this plan/progress record and repository porting guidance.

## CI and validation ledger

| Check | Result | Evidence |
|---|---|---|
| PR #4 / PR #8 mergeability | Both mergeable, both draft | GitHub PR metadata checked 2026-12-19 |
| Existing PR head status contexts | No status/check-run records returned by the status and workflow-run queries in this audit | Not a pass; integration branch CI must run |
| Combined integration build/tests | Pending | Exact-head workflow to be checked after branch/PR creation |

## Clean-room and provenance decisions

- OpenEra CONTRIBUTING.md is authoritative.
- Do not import VIctory's undocumented runtime provider GUIDs or vtable slots. OpenEra must independently observe these through its own recording probes and self-authored test programs.
- VIctory's BCPack table file is explicitly exceptional; no table data is copied as part of this work.
- VIctory's XMA2 implementation is a separate code-plus-data review. Verify exact source revision, notices, dependencies, and table provenance before adapting.
- No game assets, proprietary binaries, dumps, or title-derived material are part of this branch.

## Next steps

1. Run exact-head Windows CI for the combined profile/save integration; fix compile, format, static-analysis, or test failures.
2. Review profile/save APIs and add further cross-process/recovery regression cases surfaced by CI.
3. Implement documented XUser/XGameSave semantics only after OpenEra independently establishes runtime API mappings; otherwise retain recording stubs.
4. Move to DirectStorage physical-page destinations and BCPack provenance review.
5. Revisit XMA2 decoding, then graphics/resource correctness and replay diagnostics.

Update this file on each substantive porting PR with exact commit, CI URL, completed/failed/skipped checks, limitations, and next steps.
