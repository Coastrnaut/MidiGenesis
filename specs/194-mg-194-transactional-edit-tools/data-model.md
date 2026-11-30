# Data Model: MG-194 Transactional edit tools

## Candidate (extended, session memory)

| Field | Type | Rule |
|---|---|---|
| id | `c_` + 32 hex | minted per session |
| projectId | `p_` + 32 hex | project the candidate belongs to |
| parentCandidateId | `c_...` or empty | empty = derived from the opened project |
| baseRevision | `r1-` + 64 hex | revision of the parent state (receipt before-revision) |
| revision | `r1-` + 64 hex | revision after the patch |
| transactionJson | string | compact MGL patch JSON that made the candidate (empty for candidates made by other means is never the case: every path uses a transaction) |
| diff | ScoreDiff | semantic difference to the parent |

Lifecycle: created by `edit.apply` (or the existing candidate-writing tools); removed by `edit.undo` (only when no candidate names
it as parent), `candidate.discard` or session close.

## Change summary (tool output)

`notes_added`, `notes_removed`, `notes_modified` (counts), `note_ids` {added, removed, modified} (<= 256 each), `chords_changed`,
`chords_before`, `chords_after`, `tracks_changed`, `sections_changed`, `plan_paths` (<= 100), `truncated` (bool).

## Restored state (undo output)

`candidate_id` (parent candidate id or "" for the project), `revision`.

## Refusal codes

`mcp.edit.stale_revision`, `mcp.edit.has_descendants`, `mcp.edit.bad_patch`, `mcp.edit.refused` (other transaction errors, with
the engine code in the message), `mcp.edit.project_mismatch`, plus workspace codes (`mcp.workspace.unknown_session`,
`unknown_project`, `unknown_candidate`, `not_open`, `too_many_candidates`).
