# Contract: in-flight uncertainty (MG-341)

See plan.md "Interfaces" for the declarations added to `include/midigenesis/workspace/request_journal.h`.

- `classifyOutcome` is pure and total (data-model.md table).
- `recordIncomplete(attempt, code, usage)`: dispatched only (`ws.journal.state`); code 1..64 `[a-z0-9._-]`.
- `pendingDecisions(limit)`: unresolved attempts with outcome never_sent, unknown or response_incomplete, oldest first;
  never writes.
- `resolve(attempt, choice, actor, options)`: actor kind user only; choice must be offered; billable retry needs
  `acknowledgePossibleDuplicateCharge`; one transaction for the resolution, the state change and (retry) the new intent.
- Explanations are plain English sentences: never_sent "This request was never sent. Nothing was charged."; unknown
  billable "The request was sent but no answer was saved. It may already have been charged; retrying may charge again.";
  response_incomplete billable "Only part of the answer arrived. It may have been charged; retrying may charge again.";
  non-billable variants say no charge applies.
