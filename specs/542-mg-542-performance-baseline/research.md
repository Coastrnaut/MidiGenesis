# Research: MG-542 Performance baseline

Sources S750, S751 (registered in docs/research/sources.json and source-register.md); notes in
docs/round3/research/performance-baseline.md.

## Peak memory per journey

- Decision: one child process per journey; report `PeakWorkingSetSize` and `PeakPagefileUsage` (peak commit charge,
  i.e. peak private bytes) from `PROCESS_MEMORY_COUNTERS_EX` at the end of the child.
- Rationale: S750 defines both as process-lifetime peaks, so a process that runs only one journey attributes its peak to
  that journey. Matches the MG-289 profile_tool convention.
- Alternatives: in-process deltas (peaks are not resettable per phase); heap hooks (miss Qt/driver allocations).

## Host load

- Decision: CPU load = 1 - idle/(kernel + user) from two `GetSystemTimes` samples 1 s apart, before and after the run;
  above 50% labels the report "loaded host".
- Rationale: S751: kernel time includes idle time and values are sums over processors, so the ratio is the busy
  fraction of all processors. Concurrent builds on this machine are common (parallel agents), and a loaded run must be
  visible.
- Alternatives: performance counters (PDH) - more setup, same information; no load record - hides noise.

## Percentiles

- Decision: nearest-rank, p-th = sorted[ceil(p*n) - 1], via the existing `roll::summarize` / MG-289 definition.
- Rationale: one definition across MG-289, MG-430 and the performance phase; exact sample values, no interpolation.

## What is "paint"

- Decision: `QWidget::render` of the layered roll into a QImage (runs the widget's real paintEvent; platform
  independent), not a screen flip.
- Limit: excludes compositor and display latency; MG-544 measures frame work per scroll/zoom/overlay.

## Repetitions

- Decision: 3 warm-ups + 30 repetitions, 2 + 10 when one probe repetition exceeds 1 s (MG-289 convention).
