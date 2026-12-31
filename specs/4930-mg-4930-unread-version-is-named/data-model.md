# Data Model (MG-4930)

| Value | Content | Rules |
|---|---|---|
| `ChangedSinceDraft::incomplete` | an older version could not be read | only when the result takes a note out |
| `ChangedSinceDraft::unread` | the numbers of those versions, ascending | empty when the number is unknown |
| `unread_versions` | the same in reports | only with `incomplete` |
