# Research: MG-3662

## R1 Command and flags
- Decision: `-p /usage --setting-sources project,local --settings {"disableAllHooks":true} --tools "" --strict-mcp-config
  --no-session-persistence`, the flags the hand-run guard used on 2026-12-13; the route's child environment
  (credential variables removed, isolation variables set).
- Rationale: same isolation as a send; never `--bare` (it forces API-key auth).

## R2 Parsing
- Decision: line-anchored "Current session: N%" and "Current week (all models): N%", N whole or decimal, 0..100; both
  required; other lines ignored; CRLF accepted.
- Alternatives: regex over the whole text (harder to read; the repository avoids regex in documented behaviour).

## R3 When to read
- Decision: at Send when the newest reading is missing or older than 600 s (the guard's freshness rule); the 5-minute
  schedule constant is exposed for the runner (MG-3656) when it lands.

## R4 Records
- Decision: one JSON line per attempt (`mg.cli_usage_reading/1`) in the studio data folder; the report text is discarded.
