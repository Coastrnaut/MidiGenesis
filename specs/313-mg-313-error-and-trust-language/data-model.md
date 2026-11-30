# Data model: MG-313 messages.json (schema 1)

## labels[]
`{domain: save|network|task|cost, label, meaning, actions: [..], forbidden: [..]}`; required labels per FR-001.

## messages[]
| Field | Rule |
|---|---|
| id | kebab-case, unique |
| trigger | non-empty |
| severity | banner, dialog, inline |
| state | {save: committed/pending/failed/none, task: none/queued/running/validated/failed/interrupted/uncertain/cancelled, usage: none/reported/unknown, network: offline/local/remote} |
| title, happened, safe, notSaved | non-empty; notSaved may be "Nothing is unsaved." only when state.save is committed or none |
| actions | 1..3 objects {label, effect}; label starts with a verb |
| today | optional note on today's equivalent message |
| sources | list of source ids or Round 3 decision refs |

Claim rules apply to title, happened, safe, notSaved and action labels.
