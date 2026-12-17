# Research: MG-3669

- **Liveness**. Decision: the lock stores pid, the process start time (`platform::processStartTime`) and the host;
  a holder is alive when it is on this host and `processStartTime(pid)` equals the stored start time (pid reuse safe),
  and its heartbeat is at most 120 s old. Rationale: existing MG-1151 seam, all three platforms. Alternative: heartbeat
  age only (slower takeover after a crash).
- **Detach**. Decision: `QProcess::startDetached(QCoreApplication::applicationFilePath(), args)` in `midigenesis_ws`.
  Rationale: no shell, own executable, one allow-listed file. Alternatives: a core launcher (core must stay free of new
  launch sites), a guard script (no new scripting).
- **Watch state**. Decision: watch keeps the byte offset of `events.log` it has printed in memory only; `--once` prints
  the whole log once. Rationale: no extra watch files; a second watcher never changes what the first sees.
- **Stall**. Decision: last progress = newest of every attempt's `started_at`/`ended_at` and the runner's start; stalled
  when cells wait, the run is `running` (status.json) and now - last progress ≥ limit. `stall.json` keyed by the last
  progress time, so one stall is reported once.
- **Heartbeat**. Decision: a runner thread refreshes `runner.lock` and `status.tsv` every 30 s (test seam: interval).
