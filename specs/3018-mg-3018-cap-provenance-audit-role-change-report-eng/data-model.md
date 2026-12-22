# Data model: MG-3018

## RoleChange (input)
| Field | Type | Rule |
|---|---|---|
| role | text | non-empty (else `orch.change_report.role`) |
| author | text, optional | absent or empty = `not_recorded` |
| accept_state | text, optional | pending, accepted, partial, declined; absent = `not_recorded`; other = `orch.change_report.accept_state` |
| patch | note patch | the mg.role.result shape (else `orch.change_report.patch`) |

## Report (`mg.role_change_report/1`)
{schema, roles:[{role, changed_bars:[...], changes:[{index, changed_bars, changed_tracks, author, accept_state}]}],
 lines:[...]}

Errors: `orch.change_report.unknown_note` (a modified or removed id not in the base song; message names role and id),
`orch.change_report.malformed` (input not a list of objects).
