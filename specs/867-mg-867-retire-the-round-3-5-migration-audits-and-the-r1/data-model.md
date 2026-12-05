# Data model: MG-867 (R6-291)

## Retired check record (row of docs/lab/engineering/rounds/round6/retired-checks.md)

| Field | Rule |
|---|---|
| CTest name | one of the 17 retired names, unique |
| script | `scripts/<one of the seven>.py` |
| verdict | `pass` or `fail` (CTest judgement: exit 0 and PASS_REGULAR_EXPRESSION matched when set) |
| exit | integer exit code of the recorded run |
| output sha256 | 64 lowercase hex, sha256 of the stored output bytes |
| output | `.autonomy/evidence/MG-867/retired/<CTest name>.log` |
| commit | 40 hex, the base commit the run used |
| script blob | 40 hex, `git rev-parse <commit>:<script>` |

## Parity record (tests/repo_check/parity/r6-291.json)

Same schema as the earlier batches: per check `tests`, `replaces`, `cases[]` with `old` and `new`
`{exit, defects, defects_digest}` (first 16 hex of the sha256 of the sorted defect lines joined by LF).

## Audit report (round6-migration)

`info` lines, `allowed:` lines, `FAIL:` problem lines and the summary `round6 migration: OK (<state>) (<s>s)` or
`round6 migration: FAILED (<n> problem[s])`; state is pre-extend, extended or amended.
