# Data model: Test hardening (MG-658)

## Named test

| Field | Meaning |
|---|---|
| name | CTest name (one of the seven of FR-001) |
| guards | Round 5 requirement ids (for example MG-621 FR-020) |
| program | runner program or script |
| pass line | PASS_REGULAR_EXPRESSION in CTest |
| planted defect | the defect used to show the test is direct |

## Planted defect record (evidence)

| Field | Meaning |
|---|---|
| test | CTest name |
| file | the product file or committed fixture edited |
| diff | unified diff of the temporary edit |
| failing run | command, exit code, failing output excerpt naming the check |
| revert | `git checkout -- <file>` and `git status` clean for that file |
| passing run | command, exit code, pass line |

Lifecycle: planted -> built -> failing run recorded -> reverted -> rebuilt -> passing run recorded. Never committed.

## Known-answer fixture case

| Field | Meaning |
|---|---|
| name | case id, unique in the file |
| composition | ppq, tempos, meters, sections, motifs, tracks with notes (see contracts/known-answer-fixtures.md) |
| expect | metric id -> `{"raw": number}` or `{"unknown": "reason substring"}`; optional `explanation` substring |
| derivation | how the expected values were computed |
