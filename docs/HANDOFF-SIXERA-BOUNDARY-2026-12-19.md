# OpenEra ↔ SixEra engineering handoff — 2026-12-19

Audience: OpenEra maintainers and engineers working on the separate SixEra title-focused fork.

## Purpose and decision

SixEra is a separate GTA VI-focused implementation targeting full viable VIctory feature parity on an OpenEra-derived C++20 / Windows x64 / D3D12 foundation. OpenEra remains a separate, general-purpose GameCore compatibility project.

**OpenEra's original `CONTRIBUTING.md` remains authoritative and unchanged.** SixEra's wider porting target, its private VIctory source reference, and its GPL-compatible source do not relax OpenEra's clean-room rules. No SixEra branch, submodule, implementation, table, title mapping or feature is an OpenEra dependency or an approved blanket backport.

## Authoritative OpenEra state

- Repository: https://github.com/HelaFaye/OpenEra
- Main baseline at handoff: `4512c123b1c4330e91daa361ebd2cc5c04b63573`
- Policy: [CONTRIBUTING.md](../CONTRIBUTING.md)
- SixEra imported this exact OpenEra commit as a source parent; SixEra work has not changed OpenEra `main` or its contribution policy.
- OpenEra's issue tracker is disabled (`has_issues=false`). Do not tell contributors to open an issue in this fork or invent issue numbers. Use focused PRs as the review/tracking unit, link related PRs, and use Discord for substantial-work announcements where appropriate.

## Current OpenEra review set

| PR | Scope | Current status |
|---|---|---|
| [#22](https://github.com/HelaFaye/OpenEra/pull/22) | Broad integration/CI validation candidate | Draft; keep as a frozen aggregate reviewer index, not a broad feature merge. Exact-head workflow [#50519210500](https://github.com/HelaFaye/OpenEra/actions/runs/50519210500) passed all four configured jobs on `e8bfac353779d4bb6e95e1916d9599f379332912`; full aggregate file-level provenance audit remains incomplete. |
| [#23](https://github.com/HelaFaye/OpenEra/pull/23) | OpenEra-local profiles and transactional local save store | Draft; mergeable. Current documentation head `e97f2859b5f2d17671642798dca0f496c44f345d` is a docs-only refresh atop validation content head `f57b9560d7fbf79f43b3966111690721d7da79c1`. Exact-head workflow [#50536138034](https://github.com/HelaFaye/OpenEra/actions/runs/50536138034) was in progress at the last inspection: compatibility docs passed, while MSVC + Core Check, Clang-CL and lint were running. The intermediate run #50535214101 was cancelled after branch advancement; earlier run [#50532853940](https://github.com/HelaFaye/OpenEra/actions/runs/50532853940) passed all four jobs on `f83a3ef...`. |
| [#24](https://github.com/HelaFaye/OpenEra/pull/24) | DirectStorage raw/zlib physical-page destinations | Draft; current head `aa939af9e158a6dd07f8f2d8a6e328b71e4219f3`. Exact-head workflow [#50532906329](https://github.com/HelaFaye/OpenEra/actions/runs/50532906329) passed all four jobs (343/343 per compiler) against former PR #23 base `f83a3ef...`. PR #23 has advanced to `e97f285...`; comparison is diverged (57 commits ahead, 5 behind). GitHub currently reports mergeable=true, but PR #24 is not synchronized with the current base. Merge-forward the latest PR #23 head, confirm the seven-file DirectStorage delta and rerun exact-head CI before merging. |
| [#25](https://github.com/HelaFaye/OpenEra/pull/25) | This documentation-only SixEra boundary handoff | Draft; mergeable. Current head `ceae6e5d6eeafe78646be85b06d3ed8cf99c6eb0`; exact-head workflow [#50535949090](https://github.com/HelaFaye/OpenEra/actions/runs/50535949090) passed all four jobs. |

All four CI jobs mean MSVC + C++ Core Check/CTest, Clang-CL/CTest, clang-format/clang-tidy, and compatibility-documentation checks. Green host CI proves only those checks on the named head; it does not prove title compatibility, FEX/Wine process start, D3D12/GPU correctness, ray tracing, performance gains, or physical-device qualification.

## OpenEra contribution boundary

OpenEra's allowed evidence remains the evidence types specified in CONTRIBUTING.md:

- publicly accessible specifications and documentation;
- inputs, outputs and side effects observed by running a title the contributor owns;
- OpenEra's own logs and self-authored probes;
- code from a license-compatible open-source project, with full attribution and notices.

The policy prohibits leaked/private SDK material, decompilation of Microsoft system binaries, copying GDK headers/samples, proprietary blobs, game assets, and copying or translating undocumented console interface layouts, vtable slots, GUIDs, calling conventions or runtime mappings from another reverse-engineering project.

**License compatibility is necessary but not sufficient.** A GPL-compatible source license does not make undocumented VIctory interface layouts or title-derived facts eligible under OpenEra's independent clean-room process. Keep facts, implementation code, generated data and exceptional tables separately attributed and reviewed.

## What belongs where

### OpenEra

Keep generally useful GameCore work here only when independently supported under the original policy:

- general PE/COFF loader correctness and runtime lifecycle;
- publicly documented Win32, D3D12 and GDK API behavior;
- generic shims and runtime services supported by public documentation or eligible OpenEra observations;
- general shader translation semantics grounded in public AMD ISA documentation and synthetic regression tests;
- diagnostics and test infrastructure with clean provenance;
- generic memory, texture, storage, queue and scheduling improvements whose behavior can be justified without importing undocumented VIctory knowledge.

The current OpenEra profile/save work remains local/offline: its profile UUID is not an XUID or XUserHandle, and the save store does not provide Xbox sign-in, provider ownership or cloud synchronization. OpenEra's DirectStorage implementation currently covers raw/zlib physical-page destinations; BCPack remains unsupported.

### SixEra

Keep title-specific and VIctory-derived development in SixEra unless an independent OpenEra review proves eligibility:

- GTA VI build profiles and per-build behavior;
- title-specific renderer patch locations, hooks, offsets, signatures and runtime mappings;
- undocumented VIctory console-interface layouts or slot mappings;
- GTA-specific input presets and rendering assumptions;
- title-derived BVH structures, descriptor bits or traversal data;
- VIctory optimizations whose behavior depends on title-specific observations not independently established under OpenEra's process.

## SixEra status snapshot

- Consumer: [HelaFaye/SixEra](https://github.com/HelaFaye/SixEra), integration branch `integration/victory-full-port-20261219`.
- Base: OpenEra commit `4512c123b1c4330e91daa361ebd2cc5c04b63573`.
- VIctory reference: private submodule `vendor/VIctory`, pinned to `8f27949d74de1da2caf8aa597fdcd328b85ea906`. Engineers and CI runners need approved read access.
- Main implementation handoff: [SixEra HANDOFF-2026-12-19.md](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/HANDOFF-2026-12-19.md).
- Full feature parity map: [VICTORY-FEATURE-PARITY.md](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/VICTORY-FEATURE-PARITY.md).
- Porting plan: [SIXERA-PORTING-PLAN.md](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/SIXERA-PORTING-PLAN.md).

| SixEra PR | Work | Exact-head CI |
|---|---|---|
| [#1](https://github.com/HelaFaye/SixEra/pull/1) | OpenEra ancestry, pinned VIctory source, policies and full parity map | Current docs-only head `1a6170b34add5c65ccaa0e028c467a1f6682b8e7`; its run [#50536613267](https://github.com/HelaFaye/SixEra/actions/runs/50536613267) is pending. Previous integration/doc head `f4387dd...` passed all four jobs in [#50535541057](https://github.com/HelaFaye/SixEra/actions/runs/50535541057). |
| [#2](https://github.com/HelaFaye/SixEra/pull/2) | Native atomic descriptor dirty-slot tracking | Head `554a9948f2740594c6e01b689a8be1b2d314e88f`; [run #50532841793](https://github.com/HelaFaye/SixEra/actions/runs/50532841793), all four jobs passed. |
| [#3](https://github.com/HelaFaye/SixEra/pull/3) | Generation-keyed descriptor records and 16,384 striped locks | Head `3495633fc40acd235141db044571499626d8696d`; [run #50533414407](https://github.com/HelaFaye/SixEra/actions/runs/50533414407), all four jobs passed. |

All three SixEra PRs are reported open, draft and mergeable in this snapshot. Recommended integration order is #1, then #2, then #3; #3 is stacked on #2. The PR #2/#3 native descriptor primitives are not yet wired into D3D12 heap creation, descriptor writes/copies, draw-time synchronization or resource lifetime. They are building blocks, not a complete descriptor mirror or a measured optimization. The full VIctory port is not complete.

### Delegated SixEra engineering ownership

Two engineer-specific handoffs have been added to the SixEra integration branch:

- **Engineer 1 — descriptor runtime integration:** [HANDOFF-ENGINEER-1-DESCRIPTORS-2026-12-19.md](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/HANDOFF-ENGINEER-1-DESCRIPTORS-2026-12-19.md). Owns descriptor heap/mirror lifetime, write/copy detection, generation invalidation, draw-time synchronization and fence-safe tests. This is the direct successor to the tested PR #2/#3 primitives.
- **Engineer 2 — submission pipeline and source validation:** [HANDOFF-ENGINEER-2-SUBMISSION-2026-12-19.md](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/HANDOFF-ENGINEER-2-SUBMISSION-2026-12-19.md). Owns thin command-list recording, bounded parallel preparation, asynchronous D3D12 submission/queue-fence ordering, and source CI/provenance triage for Belobug PR #9.

Shared SixEra interface contract: Engineer 1 defines the descriptor pre-submit synchronization hook; Engineer 2 owns the queue/submission boundary and invokes that hook before submitting the corresponding command batch. Agree on signature, ordering, lifetime and failure handling before changing shared integration files. These assignments are confined to SixEra and do not authorize OpenEra code changes or backports.

### VIctory source-repository and BCPack caveat

The source handoff is [Belobug-HUD-Audit-Handoff PR #9](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/pull/9) in a private repository; engineers need authorized access. The current docs head is `b0ec9b8bbae497db1fb17754c28e98fe907f3cb6`; latest completed run [#50535555013](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/actions/runs/50535555013) on preceding docs head `84a903d...` failed Default tests, Diagnostics tests, Clippy and `check`. Earlier runs [#50534044666](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/actions/runs/50534044666), [#50533747359](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/actions/runs/50533747359) and [#50530906986](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/actions/runs/50530906986) show the same failing job set. The connected log endpoint did not expose usable logs, so the root cause is unknown. Engineer 2 owns authorized log/reproduction triage before PR #9 is relied on as a clean source baseline. The root cause remains unknown; do not infer it from the job names.

The Belobug source handoff identifies `crates/victory-formats/src/bcpack-tables.bin` as outside that repository's licence. SixEra must not copy, redistribute, link or bundle that table without separate permission or a lawfully obtained replacement. OpenEra likewise keeps its own BCPack status unsupported; this SixEra source exception does not authorize an OpenEra import.

## Backport process

Because OpenEra's issue tracker is disabled, a SixEra engineer proposing a general improvement should:

1. Describe the generic problem in a focused OpenEra PR (or an available external tracking issue if a maintainer chooses to track it elsewhere); do not attach or link game files or dumps.
2. Cite public documentation or provide a reproducible OpenEra observation from a title the contributor owns.
3. If source reuse is proposed, record the exact project, revision, path, licence and copyright notices; separate code from facts, generated data and tables.
4. For undocumented interfaces, independently use OpenEra's recording-stand-in and self-authored probe procedure. Never copy a VIctory/SixEra layout or mapping.
5. Fill in the OpenEra PR template: Summary, Reviewer notes, Public references, Testing and Checklist. Link related OpenEra PRs and explain the disabled issue tracker.
6. Run every applicable exact-head OpenEra CI gate and keep the contribution separate until it has been reviewed.

No subtree merge, wholesale cherry-pick, private submodule dependency or blanket backport from SixEra is authorized by this handoff.

## OpenEra verification checklist

For any proposed OpenEra contribution, follow CONTRIBUTING.md and AGENTS.md:

- [ ] Public provenance and licensing review is complete at file/table/data granularity.
- [ ] No prohibited SDK headers, leaked code, disassembly, proprietary blobs, keys, firmware, binaries, game assets or copied undocumented mappings are present.
- [ ] Changed C++ files pass clang-format and clang-tidy.
- [ ] MSVC builds with C++ Core Check and CTest pass.
- [ ] Clang-CL build and CTest pass.
- [ ] Compatibility documentation checks pass when applicable.
- [ ] Exact PR head, CI links, limitations and remaining work are recorded in the progress ledger.
- [ ] New commit subjects follow `subsystem: summary` using only `core`, `loader`, `kernel`, `graphics`, `app`, `tests`, `tooling` or `docs`. Preserve published nonconforming history; do not rewrite/force-push it.

A pre-work community announcement has not been verified for the earlier work. Before the next substantial OpenEra workstream, announce on [OpenEra Discord](https://discord.gg/openera) where appropriate and retain a link. Do not claim that an announcement was made unless there is a verifiable record.

## References

- [OpenEra CONTRIBUTING.md](https://github.com/HelaFaye/OpenEra/blob/main/CONTRIBUTING.md)
- [OpenEra AGENTS.md](https://github.com/HelaFaye/OpenEra/blob/main/AGENTS.md)
- [OpenEra PR template](https://github.com/HelaFaye/OpenEra/blob/main/.github/pull_request_template.md)
- [SixEra full-port handoff](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/HANDOFF-2026-12-19.md)
- [SixEra feature parity matrix](https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/VICTORY-FEATURE-PARITY.md)
- [Belobug source handoff PR #9](https://github.com/HelaFaye/Belobug-HUD-Audit-Handoff/pull/9)
