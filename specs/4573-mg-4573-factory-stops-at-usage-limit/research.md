# Research: MG-4573

- **Decision**: the estimate is the largest settled use of one song of this arm in this run folder, per window. **Rationale**: careful for money; the data are already
  in `record.json` (factory_run.cpp:1074-1077, :1464-1484). **Alternatives**: the mean (lets about half the songs pass the limit); a fixed figure per model (not measured).
- **Decision**: going sends count one estimate each. **Rationale**: with `--jobs 2+` the figure lags the going songs. **Alternative**: count only the next song (two
  going songs could both pass).
- **Decision**: no override. **Rationale**: the consent covers a pause limit; a send beyond it is not approved. **Alternative**: an `--allow-over` flag (rejected).
- **Decision**: reuse MG-3910's wait. **Rationale**: one wait loop, already tested (`cli.factory_reset_wait`). **Alternative**: a new loop.
- Read in the code, not reproduced: the stop today is the figure alone (:159, :161); the limits are `kCliWeeklyStopPercent` 100 (cli_send_guard.h:25) and
  `Arm::pauseLimit` 1..95 (factory_spec.cpp:72-74).

## 2026-12-25 (ruling 327 on research's JPEND letter E)

- **Decision**: the estimate counts for the five-hour window only; the week runs to 100%. **Rationale**: owner decisions 338 and 341; a whole-number weekly figure
  made a 0.2-point song count 1 and stopped runs at 99% (one job) or 68% (8 jobs). **Alternative**: keep the weekly check (rejected by the ruling).
- **Decision**: divide a song's rise by the average number of the run's songs going while it ran. **Rationale**: the login's rise during one song holds the other
  songs' use too; multiplying it again by the songs going counted them twice (8 jobs at a true 0.5 points stopped at 68%). **Alternative**: divide by the jobs
  setting (wrong when fewer songs overlap).
- **Decision**: wait for an own song when the next song fits alone. **Rationale**: the run's own songs end and free their reserve; ending the run there stopped an
  unattended run early for no lack of usage. **Alternative**: pause (rejected).
- **Decision**: readings bound in time (before at most 300 s old and at or before the start; after at or after the end). **Rationale**: a shared reading from before
  a song's end gave a use of 0 and no estimate. **Alternative**: accept any valid reading (the fault).
- **Decision**: an estimate that alone reaches the limit pauses at once. **Rationale**: no reset can make room; waiting up to 168 h helps nobody.

## 2026-12-25, second (ruling 356)

- **Decision**: a reading without a five-hour figure, or from before the run's last song ended, never answers the check; the runner takes a full report.
  **Rationale**: a reply's own event has a weekly figure only and is shared for 300 s, so the check let every song through on the real route. **Alternative**:
  keep MG-3929's one read per batch (rejected: the check would do nothing there).
- **Decision**: "about", not "at most". **Rationale**: after division by an average and with whole percents, one song may use more than the estimate.
