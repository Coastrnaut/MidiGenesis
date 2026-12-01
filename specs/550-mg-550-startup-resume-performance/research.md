# Research: MG-550 Startup/resume performance

- Decision: phase-based progress with a 500 ms appearance delay. Rationale: S756 (existing source, Nielsen): about 1 s
  keeps the flow, beyond about 10 s progress feedback is needed; showing named phases from 0.5 s avoids a flashing
  dialog for fast opens while large songs (seconds) always get it. Alternative: an indeterminate busy cursor (no
  information); a determinate per-byte bar (the head read is one library call; no byte progress available).
- Decision: cancel only before any write. Rationale: autocreator section 5 (no destructive default, committed
  boundaries); the recovery marks and the session-start checkpoint are single committed steps that must not be cut.
- Decision: measure in-process with fresh documents, 5 repetitions, nearest-rank p95; host load from GetSystemTimes
  (S751, existing source, as in MG-542..546). Alternative: separate processes per repetition (adds process start, which
  MG-542 already measures).
- Sources: S756 and S751 reused (the source-ID range given to this branch is exhausted; see the MG-547 note on the
  collision with MG-452..456).
