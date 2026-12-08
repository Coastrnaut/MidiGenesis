# Contract: slim run_experiment.py and studio.py (row O9)

## run_experiment.py
| form | exit codes kept | notes |
|---|---|---|
| `Exx ...` entry run | 0, 2, 3, 5, 7 | texts of MG-951's table; `--bin-root` never in tests |
| `--entry <prereg.md> ...` | 0, 2, 5, 7 | not_frozen, freeze_mismatch, fixture_mismatch as today |
| `analysis-step --state FILE` | 0, 2, 3, 5 | started by mg_evidence run only |
| `deviations`, `deviation-summary` | 0, 2, 3 | forwarded or kept (spec clarification) |
| mg_evidence absent | 3 | `error: mg_evidence not found (looked in: ...)` |

## studio.py
| form | exit codes kept | notes |
|---|---|---|
| `op <verb> ...` (nine verbs) | 0, 2, 3, 5, 7 | passthrough of mg_evidence op; `MG_OP_PYTHON` set |
| `op` with an unknown verb | 2 | `op.usage.unknown_verb` from mg_evidence |
| `client-api write|check --bin DIR` | as today | client region unchanged |
| mg_evidence absent | 3 | `op.io.evidence_missing` JSON error, same envelope |

Exit 1 is listed with its reason (internal error, not plantable without a fault hook) and not planted.

## Tests
- `governance.r7_no_duplicate_checks`: PASS `r7_no_duplicate_checks: OK`, FAIL `(^|\n)FAIL `; planted copy defining one
  moved name must fail; no build target.
- `research.r7_runner_slim`: PASS `r7_runner_slim: OK`, FAIL `(^|\n)FAIL `; registered only if TARGET midigenesis_ws AND
  TARGET mg_evidence; TIMEOUT 900; a planted case with a wrong expected exit must fail.
