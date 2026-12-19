# AGENTS.md

Repository-wide instructions for OpenEra. Follow these together with CONTRIBUTING.md, the README, and the current compatibility and porting records.

## Repository state and safety

- Before working, read this file, CONTRIBUTING.md, README.md, COMPATIBILITY.md, docs/PORTING-PLAN.md, and docs/PORTING-PROGRESS.md when present. Inspect the current branch, remote refs, recent commits, working-tree status, and relevant source/tests.
- Preserve existing branches, pull requests, and working trees. Do not reset, clean, force-checkout, force-push, or overwrite other work. Fetching is not permission to merge.
- Keep OpenEra a general Xbox GameCore compatibility layer. Do not turn it into a title-specific fork or copy per-game patches as general behavior.
- Keep proprietary game files, dumps, binaries, assets, keys, certificates, and derived copyrighted data out of Git, CI, issues, and pull requests.

## Clean-room and provenance

- CONTRIBUTING.md is authoritative for clean-room restrictions. Use public documentation, observable behavior from titles the user owns, OpenEra's own logs, and compatible open-source code.
- Do not copy or translate undocumented reverse-engineered GUIDs, interface layouts, vtable slots, calling conventions, or runtime mappings from another reverse-engineered project. Obtain independent evidence using OpenEra's recording workflow and self-authored probes.
- OpenEra is GPL-3.0. When porting code, verify the exact source revision and file-level notices, preserve required notices, and record source project, commit, path, and license in code/docs. Treat third-party data tables and binary constants separately from decoder/algorithm source.
- Distinguish documented API semantics from observed console behavior and assumptions. Keep unknown behavior recorded or stubbed rather than guessing.
- Do not claim Xbox identity, authentication, cloud synchronization, package encryption/decryption, full DSP, or title compatibility where only a local/offline approximation exists.

## Implementation and verification

- Prefer small, independently reviewable changes with regression tests. Reuse OpenEra's existing abstractions and preserve API/ABI contracts.
- For profile and save work, preserve the distinction between an OpenEra-local profile UUID, an Xbox XUID, an XUserHandle, and a service configuration identifier. Local profile selection is not Xbox sign-in.
- For DirectStorage, verify request structure and flag semantics against public documentation and OpenEra-observed calls. Keep BCPack table provenance separate from algorithm code; never import unreviewed exceptional data.
- For audio, distinguish APU memory and XMA2 decode from the still-unimplemented SHAPE mixing/DSP pipeline.
- For graphics, prioritize correctness and deterministic tests before performance tuning. Do not claim visual correctness or compatibility from compilation or synthetic tests alone.
- Read existing CI workflows; verify the exact head commit and inspect failed jobs/logs. A queued workflow or source-only check is not a pass.
- Run narrow tests first, then formatting, static analysis, full workspace tests, and platform-specific runtime validation as applicable. Windows-only changes need Windows CI or a Windows test environment.
- Keep PORTING-PLAN.md and PORTING-PROGRESS.md accurate. Record exact commits, PRs, CI links/results, completed/failed/skipped checks, limitations, and next steps.


## Fork-specific contribution tracking

- The `HelaFaye/OpenEra` fork currently has GitHub Issues disabled (`has_issues=false`). Do not invent issue numbers or link a pull request as though it were an issue. Link related PRs and state the limitation in the PR body.
- The upstream CONTRIBUTING requirement to announce substantial work still applies. Use the project Discord where appropriate; record a verifiable announcement link in the PR or progress document when one exists.
