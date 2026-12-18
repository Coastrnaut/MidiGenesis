# Data model: MG-3681

## Case table row (contracts/cases.md)

| Field | Rule |
|---|---|
| Case | the acceptance case name (unique) |
| Status | exactly one of `guarded`, `covered by <feature>`, `blocked` (owning feature named), `gap` (Python-only, by ruling), or `rule` |
| Guard (ctest) | ctest names for `guarded` (each unlabeled for the gate); the current windows_only tests for `gap`; none for `blocked` |
| Product guard | the product code or refusal code that holds the case |

FR-001 names three statuses. The table also uses `gap` (Python-only by the lead ruling of 17 Dec, research R2) and
`rule` (the fixture rule of FR-004, not a case to guard). Both are recorded readings of FR-001; spec.md stays as gated.

## Guarded list (tests/cli/regress_cases.txt)

One ctest name per line (`#` comments allowed): the machine-readable copy of the guarded column. `regress.labels`
requires each name to exist in the configured suite and carry none of `full`, `tier_extended`, `history`,
`windows_only`.

## Joined reply (FR-003)

Input: `<reply dir>/record.json` with schema `mg.factory.attempt/1`. When it has a `joined` object or `turns` > 1, the
reply is a joined reply. Output in the post record: `first_pass` = (kind is `first`) and not joined; `joined_reply:
true` only when joined (absent otherwise, so records of single-turn replies are unchanged).
