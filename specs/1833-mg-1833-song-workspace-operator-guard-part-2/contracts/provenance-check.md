# Contract: mg_evidence provenance-check

`mg_evidence provenance-check --attempts FILE --plan FILE --registration FILE [--wire-log FILE] --out FILE`

| Situation | Exit | Report |
|-----------|------|--------|
| all match | 0 | verdict pass |
| any mismatch | 5 | verdict not_run, reason provenance_mismatch, every mismatch listed |
| no wire log | 5 | not_run provenance_mismatch; model rules in `not_checked` |
| malformed input | 7 | none (`evidence.provenance.input`) |

Reads its inputs only; writes only `--out`; starts no program; no network; never prints secret-like values.
