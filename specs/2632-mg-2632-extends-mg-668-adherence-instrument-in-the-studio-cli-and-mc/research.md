# Research: MG-2632

## R1 What "default" means
- Decision: the values a song has when its plan states no TEMPO, METER or KEY: 120 BPM (mgl/timeline.h kDefaultBpm),
  4/4 and C major (Composition defaults).
- Rationale: a target equal to these is met by any song that ignores it, so it says nothing about adherence.
- Alternatives: genre-dependent defaults (no stable source; rejected); dropping default-valued fields from the score
  (would change MG-668 verdicts; rejected).

## R2 Where to compute
- Decision: from the finished report JSON (fields `given`, `requested`, `pass`).
- Rationale: one rule for CLI and MCP; the instrument builder and its goldens stay untouched.

## R3 Opt-in
- Decision: `--baseline` / `baseline: true`; absent means byte-identical output.
- Rationale: frozen evidence entries (tests/evidence/entries/*/adherence*.json) hold MG-668 reports.

## R4 Requested-text comparison
- Decision: tempo compared numerically with 120 (|x - 120| < 1e-9); metre text equal to "4/4"; key text equal to
  "C major" (the instrument prints keys as "<tonic> <scale>").
