# Research: usage-reader-shared

- R1 Decision: the login key is sha256 of the CLAUDE_CONFIG_DIR value in the child environment (absolute, cleaned), or of
  "default" when unset. Rationale: names the login without storing a path, key or account name. Alternative: the account
  e-mail from the report (rejected: personal data).
- R2 Decision: the shared file sits beside the turn lock (`midigenesis-claude-usage-shared.json` in the temporary
  folder) and is written with QSaveFile (atomic rename). Rationale: same scope as the lock. Alternative: per run folder
  (rejected: runs could not see each other).
- R3 Decision: heading lines are the two exact prefixes seen in the recorded report. Rationale: narrow, so a model reply
  quoting other words still reads as a suspected reply. Alternative: any line with "usage" (rejected: too wide).
- R4 Decision: the shared reading is checked after taking the turn (or after the wait runs out). Rationale: covers both a
  run that waited and one that starts while a fresh file exists.
