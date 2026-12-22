# Access telemetry

Each opted-in OpenEra run writes two local files in the run's report folder: a human-readable `access.txt` and a versioned, machine-readable `access.json`. The existing `summary.txt` remains the concise run-status and unimplemented-call report. The JSON sidecar uses `repack.upload/access-profile`, format version 1, and exports every stored range rather than the text report's top-128 view.

## Enable collection

Collection is opt-in. Set `diagnostics.access_stats = true` in the user's `openera.toml` or the title-specific `openera.toml`. It defaults to `false`. The existing `openera config` command shows the effective value and which configuration layer supplied it. When disabled, the DirectStorage read path performs only an enable-state check: it does not sample the clock, take the telemetry mutex, update counters, or touch provenance maps. When enabled, statistics are reset at run start and disabled again after the run report is finalized.

## Current coverage

- Successful and partial DirectStorage reads from file-backed sources, with UTF-8 title-relative path, source offset, byte count and time spent in the source-read operation.
- DirectStorage requests whose source is a memory address, including request count, bytes and source-copy duration.
- Repeated 64 KiB source-offset buckets, so repeated requests to the same archive ranges become visible.
- Memory destinations registered with their source origin. One-to-one copies retain exact source-offset attribution. Decompressed or otherwise transformed destinations retain only a `source_span` attribution.
- Explicit memory-source requests can be mapped back through tracked destinations to their source archive ranges. Unmapped memory sources are reported as `address_only`.

The 64 KiB bucket is a prioritization/reporting granularity. It does not claim that a request accessed every byte in the bucket. Exact file-backed ranges report touched buckets. Approximate `source_span` mappings and `address_only` ranges retain the known source extent or observed memory extent; they are not split into invented byte-accurate subranges.

## File formats and completeness

`access.txt` is intended for local human inspection. It shows at most 128 ranges, ordered by request count, and states the number shown, the total number recorded, and how many rows were omitted. If the total exceeds 128, the text report remains incomplete.

`access.json` is schema version 1 and includes every range present in the snapshot, with `range_count` and `omitted_range_count: 0`. It carries explicit coverage metadata and a `dropped_event_count`; `ranges_complete` is false when the collector caught an event-recording or provenance-tracking failure. Unknown run metadata, file sizes, hashes and producer revision are `null`, not guessed.

The JSON export redacts process addresses. For an `address_only` range, `source_id` and `offset_bytes` are `null`, while `extent_bytes` records the observed memory-range size. It never writes the raw virtual address. The legacy `access.txt` retains the address for local diagnosis, so keep that text file local and never upload or publish it.

The JSON paths are UTF-8. Title-relative sources are identified by opaque per-report source IDs. Files outside the title root are represented by a generic `outside_title` scope with a null path; unknown sources also have a null path.

## Allocation lifetime invalidation

Memory provenance is invalidated after successful VirtualFree operations. For MEM_RELEASE, and for MEM_DECOMMIT with a zero byte count (which decommits the complete reservation), the shim queries and invalidates the full allocation range rather than only the base pointer. This includes provenance registered at interior destination addresses. Partial decommits invalidate only the requested region. Synthetic shim tests exercise both full-release and full-decommit behavior.

## Important measurement limits

This is not a general memory-access profiler. It does **not** count arbitrary CPU loads/stores or GPU shader memory operations, and it does not observe every Win32 or C runtime file read. It counts the DirectStorage source operations routed through OpenEra's current DirectStorage implementation, plus memory-origin correlations that implementation can establish.

Durations are time spent performing the measured source operation in the DirectStorage worker. They are not physical-device service times, storage queue latency, or end-to-end request latency. An operation touching multiple exact buckets contributes its full duration to each touched bucket, so per-range durations are not additive. Correlate with Windows ETW/WPA when device-level latency or broader process I/O measurements are required.

A `source_span` is intentionally approximate: decompression and size-changing transformations do not provide a one-to-one mapping from destination addresses to source offsets. OpenEra must never label those offsets exact.

## Final snapshot semantics

At report finish, the collector rejects new access operations and drains DirectStorage requests already executing before generating the final access reports. `Execute()` holds a thread-affine `OperationScope` from before the source read through its file/memory counters and provenance registration/copy. On normal finalization, the collector waits for all active scopes; an operation already holding a scope may finish recording even after the enabled flag is cleared. Only after that drain are memory-origin mappings cleared and the final report snapshot written.

The title-crash callback can finish a report on the same worker thread that owns an operation scope. To avoid waiting for that thread's own stack to unwind, finalization identifies scopes owned by the calling thread, drains all scopes on other threads, revokes the caller's unfinished scope(s), and increments the dropped-event count for them. This freezes the report as incomplete rather than deadlocking or allowing post-snapshot mutation. The scope is non-movable/thread-affine. Synthetic concurrency tests cover both cross-thread draining (including preserving file-read and provenance updates) and same-thread crash-style finalization.

The per-thread active-scope map is allocated lazily inside `BeginOperation()`'s guarded path, so construction of the collector remains non-throwing. Each scope also carries a run generation. Freezing increments the generation after all other threads drain; re-enabling collection starts a new generation. A revoked scope therefore remains invalid even after a later run enables collection. Synthetic same-thread coverage verifies that a stale scope cannot record into the subsequent run, while a newly acquired scope can.

## Data handling

No file contents are captured. Paths, offsets, frequencies and timing are still potentially sensitive game-derived metadata. Although JSON redacts process addresses, it is not automatically safe to share.

Keep real run reports, traces and title-specific profiles in the local title-data directory. Do not commit, attach, upload to public CI, or publish these reports. Repository tests use synthetic file names, addresses and counters only.
