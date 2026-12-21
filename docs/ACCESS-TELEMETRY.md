# Access telemetry

OpenEra writes run-scoped DirectStorage access counters to
`%LOCALAPPDATA%\\OpenEra\\Titles\\<identity>\\Reports\\<run>\\access.txt`.
The existing `summary.txt` remains the concise run-status and unimplemented-call report.

## Enable collection

Collection is opt-in. Set `diagnostics.access_stats = true` in the user's `openera.toml` or the title-specific `openera.toml`. It defaults to `false`. The existing `openera config` command shows the effective value and which configuration layer supplied it. When disabled, DirectStorage hooks return before taking the telemetry mutex or updating maps; an `access.txt` report is not written. When enabled, statistics are reset at run start and disabled again after the run report is finalized.

## Current coverage

- Successful and partial DirectStorage reads from file-backed sources, with title-relative path, source offset, byte count and time spent in the source-read operation.
- DirectStorage requests whose source is a memory address, including request count, bytes and source-copy duration.
- Repeated 64 KiB source-offset buckets, so repeated requests to the same archive ranges become visible.
- Memory destinations registered with their source origin. One-to-one copies retain exact source-offset attribution. Decompressed or otherwise transformed destinations retain only a `source-span` attribution.
- Explicit memory-source requests can be mapped back through tracked destinations to their source archive ranges. Unmapped memory sources are reported as `address-only`.

The 64 KiB bucket is a prioritization/reporting granularity. It does not claim that a request accessed every byte in the bucket. Exact file-backed ranges report touched buckets. Approximate `source-span` mappings and `address-only` ranges retain their starting offset/address and complete `extent bytes`; they are not split into invented byte-accurate subranges.

## Important limits

This is not a general memory-access profiler. It does **not** count arbitrary CPU loads/stores or GPU shader memory operations, and it does not observe every Win32 or C runtime file read. It counts the DirectStorage source operations routed through OpenEra's current DirectStorage implementation, plus memory-origin correlations that implementation can establish.

Durations are time spent performing the measured source operation in the DirectStorage worker. They are not physical-device service times, storage queue latency, or end-to-end request latency. Correlate with Windows ETW/WPA when those measurements are required.

A `source-span` is intentionally approximate: decompression and size-changing transformations do not provide a one-to-one mapping from destination addresses to source offsets. OpenEra must never label those offsets exact.

## Report completeness and address handling

The human-readable report shows at most 128 ranges, ordered by request count. It now states the number shown, the total number recorded, and how many rows were omitted. When the total exceeds 128, the report is still incomplete; do not treat it as a full profile or use it as the sole input to a repack decision.

For `address-only` rows, the `offset` is a process virtual address, not a source-file offset. It cannot be mapped to an archive entry and is sensitive process metadata. Keep the raw report local and never upload or publish it. The report also states that a single source operation touching multiple buckets can contribute its full duration to each bucket; do not sum those row durations as total or device I/O time.

## Data handling

No file contents are captured. Paths are title-relative when they refer to the active title file system; external paths use a generic marker. Offsets, filenames, frequency and timing are still potentially sensitive game-derived metadata.

Keep real run reports, traces and title-specific profiles in the local title-data directory. Do not commit, attach, upload to public CI, or publish these reports. Repository tests use synthetic file names and addresses only.
