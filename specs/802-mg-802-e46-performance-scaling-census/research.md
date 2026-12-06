# Research: MG-802 (E46)

- Decision: drive `studio bench run` with `--params` JSON (grid, warmup, iterations). Checked on the slot build: the
  smoke grid with 2 iterations ran in 2.8 s and returned mg.bench.v1 with cells (bars, tracks, notes, six stages with
  median/p95/samples/ok), engines, host (cpu, logical processors, RAM, OS; no user or machine name), build, load note
  and one peak_working_set_bytes. Alternative: time `studio export` per song from outside the process (rejected: the
  entry asks single-process timings, and the runner records no wall time).
- Decision: one invocation per census (no cell selection). Alternative: `merge` of earlier reports gives
  invocation-level medians but still no per-cell process (not used; the repeat census is the registered baseline).
- Decision: slopes by plain least squares on logs, written in the analysis (the stats module has no regression).
- Decision: "looks superlinear" = slope > 1.0 in both censuses, listed only (the registered analysis plan forbids a
  threshold comparison, so it never decides the outcome; lead decision, reversible).
