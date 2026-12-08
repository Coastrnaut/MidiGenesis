# Contract: `mg_evidence entry` for E43 (MG-935; shared command shape of MG-930)

| command | arguments | result | exits |
|---|---|---|---|
| `entry describe` | `--entry E43` | mg.entry.describe/1 | 0, 2 |
| `entry analyze` | `--entry E43 --run DIR [--root DIR] [--test-overrides FILE]` | the E43 result object (as result.json) | 0 (any outcome), 2, 3 (run folder missing), 5 (steps.json malformed), 7 (recorded refusal, overrides in registered mode, not overridable name) |

Refusals (exit 7, technical-failure attempt line, no result.json): `recorded.no_manifest`, `recorded.unlisted`,
`recorded.other_run`, `recorded.missing`, `recorded.hash_mismatch`, `entry.refused.overrides_registered`. A fixed
constant in --test-overrides is the shared `entry.validation.override_fixed` (exit 5).

## Studio calls (row O10)

Per H song then per M song, per seed in order, until the first failed seed:
`validity levels --input <song> --seed <seed>` plus `--construct a,b` only when CONSTRUCTS is set. No other call.

## Keys read from studio output (condition 9)

`result.levels`, `result.pieces[].construct`, `.level`, `.status`, `.piece_sha256`, `.label.output_sha256`,
`.label.eligible`, `.label.planted`, `result.song.<construct>.<metric>[]`.

## Overridable constants

CONSTRUCTS, MAX_SONGS, SEEDS, RESAMPLES; written as `overrides` into result.json and manifest.json.

Optional keys (strict-reader rule, condition 10): filled at implementation from the emitter source, one row per key read: key | emitter src file:line | omission condition | old default kept. Every key not listed here is required (missing = exit 5, technical-failure record naming key and file).

## Implementation revision (2026-12-07)

- No `--root`: steps.json `context.root` (relative to the run folder). Fixed override: `entry.validation.override_fixed`
  (exit 5). A refused recorded read is a technical failure and excludes that song (`recorded input <reason>`); a missing
  listing gives `recorded.no_manifest` per call (no required read exists outside the per-song calls).
- Optional keys: none. Every key read is always emitted: `result.levels`, `result.pieces`, `result.song`
  (src/cli/studio_validity.cpp:378-380); `pieces[].construct|level|status|label|piece_sha256` (output schema,
  src/cli/studio_validity.cpp:516; set at 351-355); `label.output_sha256|eligible|planted` (planting label read at
  src/cli/studio_validity.cpp:330-337). Missing any of them = exit 5 `entry.validation.missing_key`. The old silent
  defaults (`res.get("levels") or LEVELS`, `piece.get("label") or {}`, `res.get("song") or {}`) are declared
  differences visible only on planted input.
