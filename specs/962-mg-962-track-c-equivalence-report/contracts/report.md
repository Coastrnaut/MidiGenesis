# Contract: Track C report and the extended check (MG-962)

## Report layout

```text
# Track C equivalence report (Round 7)
Report status: in-progress | complete
Path-map commit: <hex>            (required when complete)
## Inputs and registration
## Shared proofs
## Orchestration (summary of equivalence/orchestration.md, rows O1-O10)
## Entries
| Entry | Features | Log | Log commit | Inputs (classes) | Identical | Tolerance | Different | Failure paths | Pinned tests | Realise | Verdict |
### Eqq details (per entry: compared files, float_order proofs, silent defaults, raise map)
## Proposed path-map rows
## Open items
## Research checks at merge
```

## Check additions

- Every `scripts/experiments/e[0-9][0-9]` folder has a row; every row has a log file that exists.
- Row cells non-empty; classes within D, S, P, I-intermediate; Verdict in pass, deviation; deviation names a row.
- `pass` with Different > 0, or a Failure paths cell missing technical_failure or not_run: `FAIL`.
- `complete` without `Path-map commit:` hex, or with a pending orchestration row: `FAIL`.
- Planted copies: report-missing-row.md, report-pass-different.md, report-complete-no-pathmap.md (each must fail).
- OK line unchanged in form: `r7_equivalence_report: OK (9 rows, 42 entries, 8 planted)` once the report exists;
  before the report exists the check runs the section rules only and says `(9 rows, 0 entries, 5 planted)`.
