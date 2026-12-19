# OpenEra ↔ SixEra engineering handoff — 2026-12-19

Audience: OpenEra maintainers and engineers working on the separate SixEra title-focused fork.

## Purpose

SixEra is being developed as a GTA VI-focused implementation of the VIctory feature set on an OpenEra-derived C++20 / Windows x64 / D3D12 foundation. OpenEra remains a separate, general-purpose GameCore compatibility project. This handoff exists to prevent the two workstreams from accidentally weakening or bypassing OpenEra's contribution rules.

## Authoritative OpenEra state

- Repository: https://github.com/HelaFaye/OpenEra
- Main baseline at handoff: `4512c123b1c4330e91daa361ebd2cc5c04b63573`
- Authoritative policy: [CONTRIBUTING.md](../CONTRIBUTING.md)
- The SixEra import uses this exact commit as its source parent. It has not changed OpenEra's branch or policy.
- SixEra review PR: https://github.com/HelaFaye/SixEra/pull/1
- SixEra integration branch: `integration/victory-full-port-20261219`

## Non-negotiable rule

**OpenEra must continue to accept only work that complies with its original CONTRIBUTING.md.** SixEra's broader GTA VI objective is not a reason to change that policy, import a whole reverse-engineering codebase, or accept title-specific data without the required provenance.

OpenEra CONTRIBUTING explicitly allows:
- public specifications and documentation;
- observable call inputs, outputs and side effects from titles the contributor owns;
- code from compatibly licensed open-source projects, with attribution.

It explicitly prohibits leaked/private SDK material, decompilation of Microsoft system binaries, copying GDK headers/samples, proprietary blobs, game assets and—most importantly here—copying undocumented console interface layouts from another reverse-engineering project.

The policy applies even where a source project's licence is GPL-compatible. Licence compatibility does not override OpenEra's clean-room evidence requirement.

## What belongs where

### OpenEra
Keep generally useful GameCore compatibility work here when it meets the existing contribution policy:
- PE/COFF loader correctness and general loader lifecycle;
- documented Win32/D3D12/API compatibility;
- generic shims and runtime service implementations supported by public documents or eligible runtime observations;
- general-purpose shader translation semantics supported by public AMD ISA and synthetic tests;
- diagnostics, performance instrumentation and test infrastructure with clean provenance;
- generic memory, texture, storage, queue and scheduling improvements whose semantics can be justified under OpenEra's policy.

### SixEra
Keep GTA VI-specific or VIctory-derived material in SixEra unless a separate OpenEra review establishes eligibility:
- GTA VI build profiles and per-build title behaviour;
- title-specific renderer patch locations, hooks, offsets, signatures and runtime mappings;
- VIctory's undocumented console-interface layouts or slot mappings;
- GTA-specific input presets and render-configuration assumptions;
- title-derived BVH structures, descriptor bits or traversal data;
- VIctory optimizations whose implementation relies on title-specific observations not independently established under OpenEra's process.

## Backport process

A SixEra engineer who identifies a generally useful improvement should:
1. Open a separate OpenEra issue describing the generic problem without attaching or linking game data.
2. Cite public documentation or provide a reproducible observation from a title the contributor owns, following CONTRIBUTING.md.
3. Identify the exact upstream source and licence if code reuse is proposed; preserve attribution.
4. Reimplement undocumented console interface behaviour through OpenEra's recording-stand-in/probe procedure; do not copy an interface layout from SixEra/VIctory.
5. Open a small, focused PR against OpenEra with the public references and all required Windows CI gates.
6. Keep the SixEra implementation separate until OpenEra accepts the independent contribution.

No subtree merge, wholesale cherry-pick or blanket backport from SixEra is authorized by this handoff.

## Current SixEra relationship

SixEra pins the private `HelaFaye/Belobug-HUD-Audit-Handoff` repository as a VIctory source submodule at `8f27949d74de1da2caf8aa597fdcd328b85ea906`. The stated goal is to port the full viable VIctory feature set into SixEra's native OpenEra-derived C++ runtime. That does not make the private VIctory source an OpenEra dependency or a new OpenEra policy.

## OpenEra verification to continue

Use the exact gates in CONTRIBUTING.md:
- clang-format on changed C++ files;
- MSVC build with C++ Core Check enabled and CTest;
- Clang-CL build and CTest;
- clang-tidy;
- compatibility-doc regeneration/checks when the status data changes;
- final diff/status review for prohibited data and attribution.

A successful OpenEra build proves only the tested source and host path. It does not establish GTA VI compatibility, renderer correctness, ray tracing or SixEra performance.

## Handoff checklist for OpenEra engineers

- [ ] Keep CONTRIBUTING.md unchanged unless OpenEra maintainers independently decide to revise it.
- [ ] Do not merge SixEra PRs or branches into OpenEra.
- [ ] Review each proposed shared fix as a new OpenEra contribution.
- [ ] Verify source provenance and policy compliance before reviewing implementation quality.
- [ ] Do not accept title assets, dumps, shader dumps, memory dumps, private SDK content or undocumented RE mappings copied from VIctory.
- [ ] Keep any approved backport narrowly scoped, attributed, tested and independently justified.

## References

- OpenEra contribution policy: https://github.com/HelaFaye/OpenEra/blob/main/CONTRIBUTING.md
- SixEra draft integration PR: https://github.com/HelaFaye/SixEra/pull/1
- SixEra integration crosswalk: https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/ENGINE-INTEGRATION.md
- SixEra plan: https://github.com/HelaFaye/SixEra/blob/integration/victory-full-port-20261219/docs/SIXERA-PORTING-PLAN.md
