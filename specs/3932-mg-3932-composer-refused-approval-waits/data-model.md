# Data model: MG-3932

No stored format changes.

| State of a change | Where it is kept | May become |
|---|---|---|
| waiting (`staged`, `restaged`) | session state "pending", coordinator row, stored session record | applied, rejected, withdrawn, or **waiting again after a refusal** |
| `applied` | after the song took it, then in all three | - |
| `rejected` | by the person | - |
| `withdrawn` | an approved change overlaps it | - |

Rule: a row says `applied` only if the song has a step or version with that content.
