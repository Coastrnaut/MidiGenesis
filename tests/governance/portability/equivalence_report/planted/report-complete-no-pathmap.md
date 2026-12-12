# Planted copy (MG-962): a complete report without a hex path-map commit; every other rule holds

Report status: complete
Path-map commit: none
Removal gate: planted

## Orchestration (summary)

| Row | Subject | Verdict |
|---|---|---|
| O1 | freeze | pass |

## Entries

| Entry | Features | Log | Log commit | Inputs (classes) | Identical | Tolerance | Different | Failure paths | Pinned tests | Realise | Verdict |
|---|---|---|---|---|---|---|---|---|---|---|---|
| E01 | MG-939 | equivalence/e01.md | f0b876384 | D, S, P | 2 | 0 | 0 | technical_failure, not_run | research.r7_equiv_e01 | n/a | pass |
| E02 | MG-930 | equivalence/e02.md | 99cea0db1 | S, I-intermediate, P | 6 | 0 | 0 | technical_failure, not_run | research.r7_equiv_e02 | n/a | deviation (deviation-log: 2026-12-08 row) |

### E01 details

- **Inputs**: D: planted
- **Compared**: planted
- **Float order**: none
- **Silent defaults**: planted
- **Raise map**: planted
- **Pinned behaviours**: planted
- **Revisions**: old planted, new planted

### E02 details

- **Inputs**: S: planted
- **Compared**: planted
- **Float order**: none
- **Silent defaults**: planted
- **Raise map**: planted
- **Pinned behaviours**: planted
- **Revisions**: old planted, new planted

## Proposed path-map rows

| Old path | New command | Commit | Tests | Source log |
|---|---|---|---|---|
| planted | planted | f0b876384 | planted | e01.md |
