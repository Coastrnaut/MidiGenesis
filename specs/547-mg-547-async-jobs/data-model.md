# Data model: MG-547 Async jobs

- **Job** (in memory): id (uint64, from 1), name, priority (interactive|normal|background), state, cancel flag, error.
  Transitions: queued -> running -> done|failed|cancelled; queued -> cancelled (body never runs). Final states are
  terminal.
- **SchedulerStats**: running, queued, peakRunning, peakQueued, completed, cancelledBeforeStart, failed.
- **UI-thread violation record**: guard name -> count (process-wide, test-resettable).
- **Studio job row** (JobManager): name, state text (queued|running|done|failed|cancelled|timeout), progress, error.
Nothing is persisted.
