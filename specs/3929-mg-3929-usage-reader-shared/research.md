# Research: usage-reader-shared

- R1 Decision: the login key is sha256 of the CLAUDE_CONFIG_DIR value in the child environment, or of
  "default" when unset. Rationale: names the login without storing a path, key or account name. Alternative: the account
  e-mail from the report (rejected: personal data).
- R2 Decision: the shared file sits beside the turn lock (`midigenesis-claude-usage-shared.json` in the temporary
  folder) and is written with QSaveFile (atomic rename). Rationale: same scope as the lock. Alternative: per run folder
  (rejected: runs could not see each other).
- R3 Decision: heading lines are the two exact prefixes seen in the recorded report. Rationale: narrow, so a model reply
  quoting other words still reads as a suspected reply. Alternative: any line with "usage" (rejected: too wide).
- R4 Decision: the shared reading is checked after taking the turn (or after the wait runs out). Rationale: covers both a
  run that waited and one that starts while a fresh file exists.
- R5 Decision: the reply's rate-limit event (stream line `rate_limit_event`, weekly window `utilization`, `status`,
  line `written_at`) is the after-send reading. Evidence: 451 events in 443 recorded f200 streams (read only) all have
  the weekly window only, status allowed, one reset time (1798146000), figures 0..0.69 and a time stamp; the lead
  measured the figure within about one point of readings typed at the same time. Undocumented by Claude Code
  (source_documented false). An earlier scan of mine reported a highest value of 0.15: that script stopped at the first
  value above 0.05 over the first 400 streams only; the full scan gives 0.69.
- R6 Decision: newest by source time counts, also when lower (owner's manual resets keep the reset time). Alternative:
  never lower within a window (rejected by the lead: every run would stay blocked after a reset).
- R7 Decision: a planted stand-in shares only with a named folder (setter or MG_TEST_USAGE_SHARE_DIR), so existing
  planted tests and parallel test runs never see each other's readings.
