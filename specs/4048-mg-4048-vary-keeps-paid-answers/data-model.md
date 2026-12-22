# Data Model: MG-4048

## ContextProviderCall (orchestration, in memory)
- existing fields, plus `onAnswer`: optional function (roleResult JSON, served model) -> Status. Set by the service.
  A seam that calls it MUST call it once per good answer, before the next send, and stop when it returns an error.

## ContextProviderReply (in memory)
- `roleResults`, `servedModels`: answers NOT yet handed to `onAnswer` (judged after the reply, as today).
- `delivered`: answers already handed to `onAnswer`.
- `requests`: requests really sent, the failed one included.
- `failure`: optional {code, message} of the request that ended the action early.

## context.result event (stored, schema unchanged id; field added)
- `outcome`: stored | refused | failed (unchanged meaning).
- `requests`: requests really sent.
- `failure` (new, optional string): the code that ended the action early while candidates were stored.
- Older records have no `failure`: read as empty.

## ContextActionView
- `failure` (new): read from the record; `stateText()` adds "; stopped early (<failure>)" for Stored with a failure.

State: Running -> (each answer stored) -> WaitingApproval (stored >= 1) or Failed (none). Unchanged transitions.
