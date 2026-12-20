# Research: Factory usage reader diagnostics (MG-3773)

## R1: Masking without regular expressions
- Decision: a hand scan. E-mail: a run of address characters, `@`, a domain with a dot → `[email]`. Token: a run of
  24+ characters from letters, digits, `_`, `-` holding both letters and digits, or any run starting `sk-` → `[token]`.
- Rationale: plain code that a reader can follow (project rule: no regex knowledge needed).

## R2: Machine-wide turn
- Decision: QLockFile `midigenesis-claude-usage.lock` in the system temporary folder, stale time 0 (a dead holder's
  lock is taken over by process check), wait up to 120 s, then read anyway.
- Alternatives: a named mutex (platform code per OS; rejected), retry only (works, but two runs keep clashing).

## R3: Where the retry lives
- Decision: the factory reader (midigenesis_ws), not the studio route, so the studio's own readings keep one line per
  press. `cli.usage.api_key_set` and `cli.usage.log_unwritable` are not retried.

## R4: Naming the file in the pause
- Decision: a failed reading carries `failureNote`; `checkUsage` appends it to the `factory.usage_unknown` message,
  which goes to status.json, the run result and the CLI output.

## R5: The retry schedule (amendment 2026-12-20)
- Decision: three retries after 3, 30 and 60 seconds (`kUsageRetryWaitsMs`, about 93 seconds), every try logged.
- Rationale: the probe showed the reader's own call reads the same report as a plain call; Music's failures were a window
  of about 6 minutes with no figures in the report. 3 seconds rides out a clash; 30 and 60 seconds ride out a short
  window. Past about 93 seconds a pause naming the masked text is the right outcome: the reading is taken under the
  runner's start lock, and a longer wait would hold every worker.
- Alternatives: one retry after 3 seconds (too short for the observed window); retrying for 6 minutes or more (holds
  the start lock too long; a person should look).
