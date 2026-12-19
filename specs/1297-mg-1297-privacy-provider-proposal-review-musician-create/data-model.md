# Data model: MG-1297

- **RevisionRequestSpec.revises** (string, default empty): id of the request this one revises; set only by
  reviseFailedRevision.
- **RevisionRequestView.revises** (string): read from the record's optional `revises` key; empty for older records.
- **Record** `revision.request` (mg.revision.request/1): optional key `revises` (written only when non-empty).
- State rule: only an original in state failed or refused can be revised; the new request starts in state saved with 0
  dispatches.
