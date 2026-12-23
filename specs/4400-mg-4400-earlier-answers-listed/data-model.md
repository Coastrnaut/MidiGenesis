# Data model: MG-4400

Result record of a contextual action (`kContextResultEvent`, schema unchanged), two optional fields, absent in older records:

| Field | Type | Meaning |
|---|---|---|
| `failureReason` | text | why storing failed, in words |
| `unstored` | whole number, 1 or more | answers that arrived and couldn't be stored |

`UnfinishedAction` (in memory only): the action's id, its session, the stored answers, whether they are already listed, the reason, and the
result record still to be written.

States: under way -> stored (listed) | failed | kept but not listed -> stored (listed) by "Open approvals", or listed as recovered after
reopening.
