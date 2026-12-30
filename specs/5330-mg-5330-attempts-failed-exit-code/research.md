# Research: MG-5330

- Decision: a row in the shared table of exit codes. Rationale: every command takes its exit code from this table; a code without a row
  counts as a fault of the program. Alternative: end the run with `studio.song.plan` instead; that would change the error code that MG-1406
  promises.
