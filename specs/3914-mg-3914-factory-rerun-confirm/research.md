# Research: MG-3914

- R1 Decision: an injectable `std::function<bool(int)>` decider, as the page's existing `setCloseAsk`. Rationale: tests
  answer without a modal loop. Alternative: a timer answering a real QMessageBox (kept for the recovery-journal tests;
  heavier here).
- R2 Decision: liveness via `fac::runnerAlive(run, now())` with the default Liveness (this host's process and heartbeat).
  Rationale: the same rule as `factory status` (MG-3772). Alternative: the page's own `running_` flag; it misses a runner
  started from the command line.
- R3 Research claim checked: factory_run_page.cpp `refresh()` and factory_ask_view.cpp (two places) call `cellStates(run)`
  with the default `runnerLive=false`, so a live runner's in-flight cell reads uncertain with "factory rerun" advice. True.
