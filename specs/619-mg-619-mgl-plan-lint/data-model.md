# Data model: MGL plan lint

## LintFinding
| field | type | rule |
|---|---|---|
| rule | string | one of the 11 rule ids or `lint.too_many_findings` |
| severity | Error / Warning | per rule (contract) |
| location | line, column | statement of the subject (track, theme, phrase, section); 0 when unknown (JSON input) |
| path | JSON pointer | `/tracks/i`, `/themes/i`, `/phrases/i`, `/sections/i` (+ field) |
| message, hint | text | sanitized, single line |
| track, section, theme | text | subjects, empty when n/a |

## LintReport
- findings: ordered by line, rule order, message; at most 100 + overflow entry.
- rulesRun, rulesSkipped (rule, reason).
- errors(), warnings(), ok() = no errors.

## EngineProbe
known, registerFeasible, minimumSpan, failure, meanHoldQuarters.

No state, no persistence; the plan (Document) is input only and is never modified.
