# OpenEra repository code status

Last verified: 2026-12-27

## Product and mainline status

OpenEra remains the general-purpose Xbox Series X|S GameCore compatibility-layer project on Windows x64. It is in early development; no commercial-title compatibility, boot-to-menu, rendering, or performance result is claimed.

The default-branch README's subsystem table remains the concise description of the implemented baseline. This document distinguishes that baseline from active pull-request work that has not yet merged into `main`.

## Active code work (not yet in main)

| PR | Scope | Exact head CI | Current state |
|---|---|---|---|
| [#30](https://github.com/HelaFaye/OpenEra/pull/30) | Generic frame-time percentile reporting (P50/P95/P99 and maximum) | [#51039611776](https://github.com/HelaFaye/OpenEra/actions/runs/51039611776) passed | Open, ready for review; not merged |
| [#14](https://github.com/HelaFaye/OpenEra/pull/14) | Synthetic RDNA2 wave32 logical-subwave regression for pixel-stage first-lane, lane-read and lane-count operations | [#52168022294](https://github.com/HelaFaye/OpenEra/actions/runs/52168022294) passed all four jobs | Open draft; test-only; no Radeon/GPU qualification |
| [#26](https://github.com/HelaFaye/OpenEra/pull/26) | Per-run DirectStorage access telemetry | [#50917607532](https://github.com/HelaFaye/OpenEra/actions/runs/50917607532) passed | Open draft; not merged |
| [#27](https://github.com/HelaFaye/OpenEra/pull/27) | Drain in-flight DirectStorage operations before report snapshots | [#50942152844](https://github.com/HelaFaye/OpenEra/actions/runs/50942152844) passed | Open draft, stacked on #26; not merged |
| [#25](https://github.com/HelaFaye/OpenEra/pull/25) | Document OpenEra/SixEra separation and backport policy | Exact-head status not asserted here | Open draft; documentation-only |

Other open PRs cover discrete graphics translator semantics, kernel async completion, shader-cache concurrency, persistent local profiles, transactional saves, and supporting tests. They remain independent review units; their presence does not mean they are in the default branch.

## Measurement and validation boundaries

- Frame-time percentile reporting is proposed in PR #30; it is not a measured performance improvement.
- DirectStorage access telemetry and snapshot-drain correctness are proposed in PRs #26/#27. Access counts, bytes, offsets and source attribution are not physical-device service latency.
- Synthetic CI and host builds validate only the code paths exercised by those tests. They do not establish title compatibility, GPU correctness, or target-hardware performance.
- PR #14 adds generated-HLSL regression coverage for logical wave32 subwaves on wider host waves. It passes exact-head host CI, but does not establish DXIL hardware execution or Radeon wave semantics.
- Heavy GPU tests, benchmarks and user-owned title runs remain local qualification work.
- SixEra-derived changes are not automatically eligible for OpenEra. Every backport must independently satisfy OpenEra's original `CONTRIBUTING.md`.

## Next engineering gates

1. Review and merge PR #30 only after normal review; then consume its generic frame-time reporting as a mainline capability.
2. Review telemetry PR #26 and its dependent drain/finalization PR #27 together, preserving their separate provenance and exact-head CI.
3. Continue API/graphics implementation in small, independently tested changes.
4. Keep the README compatibility claims conservative until a reproducible user-owned title run supports stronger claims.

## Status vocabulary

- **In main** means merged into the default branch.
- **Open PR** means proposed code, not part of the default branch.
- **CI passed** applies only to the exact commit named by the workflow run.
- **Qualified** means the relevant real runtime/device/title test has actually been performed; CI success alone is not qualification.
