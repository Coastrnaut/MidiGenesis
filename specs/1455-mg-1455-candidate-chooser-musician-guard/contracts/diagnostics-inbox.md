# Contract: diagnostics inbox (MG-1455)
- `ApprovalInbox::diagnostics`: one `DiagnosticEntry` per quarantined outcome record, never in `items` or `recovered`.
- `issueBar(base, draft, issue)`: 1-based bar or none; never guesses.
- `ApprovalInboxActions::decide` on a Patch item without a candidate hash: `orch.inbox.quarantined`, nothing written.
- Text: `quarantined - bass_specialist - bars 5-8: ingest.scope note outside the task bars (bar 9)`.
