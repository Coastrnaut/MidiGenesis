# Research: MG-3013

## R1 Where roles are shown today
Composer session rows carry `p.role` (composer_session.cpp:665, 673); approval inbox rows `q(i.role)` (approval_inbox_panel.cpp:153, 168) and `InboxItem::title` puts the role only for patches (approval_inbox.cpp:104); the proposal detail header prints `v.role` (proposal_detail_panel.cpp:89). An empty role prints as an empty cell.

## R2 Why unfinished roles look finished
`buildRecord` (composer_session.cpp:695-703) writes "done" for every role when the session is completed or budget_exhausted; `finishRefresh` (632-650) prints "Session completed: N change(s) await your approval". The coordinator already knows `skippedRoles`, `startedRoles` and each role's `RoleOutcome`.
Decision: compute completion from those three (no new coordinator state). Rationale: the data exists; the fix is in what is shown and stored.

## R3 Stored record compatibility
`text()` accepts a missing key, so an optional `reason` reads old records unchanged; writing it only when non-empty keeps fully finished records byte-identical. The schema id stays mg.composer.session/1 (an added optional field).
Alternatives: a new status value "incomplete" (rejected: older readers would refuse an unknown status? they do not check values, but the stored list in session_record.h is documented; keep it).

## R4 Cut-off
Decision: the role's last RoleOutcome with truncatedResponses > 0 (clarified).
