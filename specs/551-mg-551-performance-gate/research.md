# Research: MG-551 Performance gate

- Decision: thresholds relative to the recorded baselines (x1.5 + 5 ms for times, x1.25 + 16 MiB for memory) rather
  than absolute limits. Rationale: the recorded reports were taken on a loaded development host with run-to-run spreads
  of up to 2x (MG-542 comparison.md, MG-545 runs); a tighter rule would flag noise. Alternative: statistical tests over
  many runs (too slow for the 1M-note cases).
- Decision: compare only on the same host (CPU, logical processors, memory). Rationale: cross-host numbers are not
  comparable and the owner has not designated a reference host.
- Decision: the gate runs benchmarks through one PowerShell runner and evaluates with one Python script; CTest checks the
  committed summary and fixtures only. Rationale: the full set takes tens of minutes and must not run in CI.
- Sources: reuses S755 (steady clock), S756 (response-time limits) and S751 (host load) already recorded for MG-544,
  MG-545 and MG-542; the source-ID range given to this branch is exhausted (see async-jobs.md).
