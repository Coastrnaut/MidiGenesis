# Contract: mg_evidence provenance-check

`mg_evidence provenance-check --attempts FILE --plan FILE --registration FILE [--attempt-records FILE] [--wire-log FILE] --out FILE`

| Situation | Exit | Report |
|-----------|------|--------|
| all match | 0 | verdict pass |
| any mismatch | 5 | verdict not_run, reason provenance_mismatch, every mismatch listed |
| no wire log | 5 | not_run provenance_mismatch; `wire_log` in `not_checked` (and the model rules, when no attempt records are given) |
| no model source (no attempt records, no legacy wire log) | 5 | not_run; `model_requested`, `model_served`, `effort` in `not_checked` |
| legacy paid-lane wire log only | 5 at best | `effort` in `not_checked` (the legacy log has no effort) |
| attempt record without a wire line | 5 | mismatch `wire_missing` |
| a call that failed (`model_served` is an empty list; in a legacy log the result line is missing or names no model) | 5 | mismatch `call_failed` naming the call; every other call is compared and listed as usual |
| every call failed | 5 | as above, and `model_served` in `not_checked` |
| malformed input | 7 | none (`evidence.provenance.input`) |

`counts` holds `recorded`, `planned`, `wire_calls`, `model_calls` and `failed_calls`.

Reads its inputs only; writes only `--out`; starts no program; no network; never prints secret-like values.
