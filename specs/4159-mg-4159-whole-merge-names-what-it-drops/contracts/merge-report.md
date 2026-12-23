# Contract: merge report and refusals (MG-4159; extends MG-3563, MG-3564)

| Scope | Chords, sections | Settings | Constraints |
|---|---|---|---|
| whole song | taken / conflict / kept when locked | taken when only incoming changed and the trial keeps locks; else `both_changed` or `locked` | `outside_scope` when incoming changed one |
| `--bars` | in the region: taken / conflict; outside: `outside_scope` | `outside_scope` | `outside_scope` |
| `--track` | `outside_scope` | `outside_scope` | `outside_scope` |

Refusal: a merge (not a promotion) with `taken` empty, no conflict and no answered conflict (an answer, "keep current" included, is a decision and is written): error `ws.merge.nothing_taken` (exit 7), message
"the merge takes nothing from <from>; left out: <items>; nothing was written", the report beside the error
(`nothing_taken: true`). The preview (`--dry-run`) and the apply give the same report.
