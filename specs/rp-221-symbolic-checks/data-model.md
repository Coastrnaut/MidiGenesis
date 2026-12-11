# Data model: Symbolic checks (RP-221)

- **Check**: id (S01-S12), level (event / score), rule, declared input (none / range / scale-only / leap limit /
  lock), overlap (E07, E49, lock tests or none), executor (bound before commit), status (`valid`, `invalid`,
  `not_run (no executor)`).
- **Fixture**: id (S01-P, S01-F, ... S12-F), planted property, event table, expected label (`pass` / `fail`), sha256
  (at run).
- **Row**: check, input (fixture or song with build and lane), label (`pass`, `fail (where)`, `not_applicable (not
  declared)`, `not_run (reason)`).
- State: list drafted → executors bound → committed (sha) → fixture rows → status → song rows (valid checks only).
