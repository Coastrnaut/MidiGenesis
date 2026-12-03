# Research notes: MG-548 Memory budgets

Sources: S750 (Microsoft PROCESS_MEMORY_COUNTERS_EX, recorded by MG-542), S818 (Microsoft Memory Limits for Windows releases).
Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S750 PROCESS_MEMORY_COUNTERS_EX | PrivateUsage = the process's commit charge (private memory committed); PeakWorkingSetSize = peak working set | Commit before/after an action measures what a long session exhausts; compare with an element-storage estimate | heap walks; working set only | `memory_budget_bench`, `perf.memory_budget_record` |
| S818 Memory limits | 64-bit user address space is 128 TB; physical memory depends on the edition (128 GB Home, 2 TB Pro) | installed memory, not address space, bounds the studio, so caps are owner-set byte budgets | fraction of RAM; no caps | `core.memory_budget_standalone`, `test_memory_budget` |

## What was built

- `mg::MemoryBudget` (mg_core): undo-history cap (default 512 MB) and rendered-audio cap (default 256 MB), each 16 MB to
  64 GB (`memory.options`), from settings in megabytes; `estimateBytes(Composition)` (element storage).
- Legacy `UndoHistory` byte cap: oldest steps dropped while the estimated bytes exceed the cap, the current state always
  kept (alone if one copy is larger than the cap), dropped steps counted; the step limit (200) unchanged.
- Studio: `memory/undoHistoryMb` and `memory/renderCacheMb` read at window start; invalid values keep the defaults and
  say so; the cap applies to the legacy history, the audio cap to the transport's render cache (MG-518); plain status
  notices when undo steps were dropped or a render was too large to keep. A song workspace keeps no song copy per
  version (durable history), so the history cap does not apply there.

## Measured on this host (`.autonomy/evidence/MG-548/memory.json`, `memory.log`)

Intel Core i9-14900K, 32 logical processors, Windows 11, Qt 6.11.1, Release, offscreen platform; load 0.50 before /
0.24 after (other agents building). Bytes; MB = 10^6 bytes.

| Case | one song copy: estimate / measured (factor) | scene | workspace: retained over 2nd half / limit | workspace peak above start | legacy history after 30 edits (12 for 1M): uncapped / capped (cap) |
|---|---|---|---|---|---|
| song160 (7k notes) | 0.51 / 0.51 MB (1.005) | 0.85 MB | 1.37 / 1.52 MB (60 versions) | 11.8 MB | 15.7 / 15.7 MB (16.8 MB; below the cap) |
| notes100k | 7.2 / 4.7 MB (0.652) | 4.3 MB | 1.03 / 14.1 MB (60 versions) | 95.7 MB | 223 / 21.6 MB (25.2 MB), 0 cap violations |
| notes1m | 72.0 / 72.2 MB (1.002) | 85.4 MB | 9.3 / 144 MB (40 versions) | 569 MB | 936 / 216 MB (252 MB), 0 cap violations |

- Song workspace: no song copy is retained per stored version - the floor of private bytes over the second half rose
  1.0 MB (notes100k, 30 versions) and 9.3 MB (notes1m, 20 versions), against 7 MB and 72 MB for a single copy. The
  series is a sawtooth: transient memory of each store (serialization of the whole song) accumulates for several
  versions (peaks 96 MB at 100k, 569 MB at 1M) and is released; this was found by the first two runs, whose slope
  criteria flagged growth (`memory-first-run.log`, `memory-second-run.log`), and is the reason the record uses the
  floor. The peak is real transient memory and matters on small machines (limit item below).
- Legacy history without a cap holds one copy per step: 223 MB after 30 edits of notes100k, 936 MB after 12 edits of
  notes1m (O(notes x steps), up to 200 steps). With the cap the history stays at or below it (0 violations).
- Rendered audio: song160 renders 321 s = 113 MB of samples (21.2 MB per minute); a 16 MB cache refused it (played,
  not kept).

## Limits

- Private bytes include allocator retention: a song-copy delta can come out below the estimate when freed memory of the
  same process is reused (notes100k factor 0.65 in the recorded run, about 1.0 elsewhere).
- The workspace series is a sawtooth: transient memory rises for several stored versions and is released; the retained
  floor is the measure, the peaks are reported. The release cadence was not attributed to a specific component.
- The shown song and the stored head can be two copies after an off-thread store (MG-547 fix): a constant factor, not
  per version.
- Rendered audio of a 5-minute song is about 113 MB as float samples; with the default 256 MB cap two such renders fit.
- Measured on one host with other agents' builds running; not a reference host.
