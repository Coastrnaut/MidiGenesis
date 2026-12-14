# Contract: candidate store (mg_core, namespace mg::edit)

| Call | Result | Refusals |
|---|---|---|
| keep(proposal, details) | id | candidate.unchanged, candidate.duplicate |
| edit(parentId, result, details) | id | candidate.unknown, candidate.unchanged, candidate.duplicate |
| discard(id) | ok | candidate.unknown, candidate.approved |
| approve(id, current, token, approver, label) | the exact result | candidate.unknown, candidate.altered, candidate.applied, candidate.sibling_approved, candidate.stale |
| undo(id, current) | the exact base | candidate.unknown, candidate.stale |
| adopt(record, base, result) | ok | candidate.duplicate |

Every refusal leaves the store unchanged. Messages end with "nothing was changed".
