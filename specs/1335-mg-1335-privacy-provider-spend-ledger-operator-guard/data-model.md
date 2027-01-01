# Data Model: MG-1335

No product schema changes.

## Test-only files
| File | Written by | Content |
|---|---|---|
| `<bin>/<cfg>/calls.txt` | stand-in CLI | one line per start other than `--version --json` (its arguments) |
| `<work>/paid_run_build/spend.jsonl` | the test | planted `mg.budget_journal/1` journal; SHA-256 compared before/after |
| `<work>/paid_run_build/jan1.json` | the test | `mg.evidence.run_profile/1`, kind `jan1`, lane, key label, `lane_keys`, `cap_usd` |

## AC-2 run (factory run folder, existing format)
| Cell | Mock reply | Expected record |
|---|---|---|
| 1 | 200 message | replied, mock |
| 2 | 400 usage-limit body | refused, attempt 1, zero reported tokens, no attempt 2 |
| 3, 4 | (none) | no attempt folder |
Run result: code `factory.spend_refusal`, exit code 5; server request count 2.

Control runs: reply 2 = 429 (`retry-after: 1`) → pause, no spend refusal; reply 2 = non-spend 400
("messages: field required") → 2 requests, cell 2 other/failed, cells 3 and 4 not sent, code `factory.unknown_failure` (MG-5006 FR-003).
