# Research: MG-4573

- **Decision**: the estimate is the largest settled use of one song of this arm in this run folder, per window. **Rationale**: careful for money; the data are already
  in `record.json` (factory_run.cpp:1074-1077, :1464-1484). **Alternatives**: the mean (lets about half the songs pass the limit); a fixed figure per model (not measured).
- **Decision**: going sends count one estimate each. **Rationale**: with `--jobs 2+` the figure lags the going songs. **Alternative**: count only the next song (two
  going songs could both pass).
- **Decision**: no override. **Rationale**: the consent covers a pause limit; a send beyond it is not approved. **Alternative**: an `--allow-over` flag (rejected).
- **Decision**: reuse MG-3910's wait. **Rationale**: one wait loop, already tested (`cli.factory_reset_wait`). **Alternative**: a new loop.
- Read in the code, not reproduced: the stop today is the figure alone (:159, :161); the limits are `kCliWeeklyStopPercent` 100 (cli_send_guard.h:25) and
  `Arm::pauseLimit` 1..95 (factory_spec.cpp:72-74).
