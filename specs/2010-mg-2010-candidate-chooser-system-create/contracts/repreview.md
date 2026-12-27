# Contract: equivalent-head re-preview (MG-2010)
- `buildApprovalInbox`: sets `equivalentHead`; stores nothing.
- `ApprovalInboxActions::repreviewEquivalent()`: one `ReplacementPreview` per re-checked item; Offered items have a new approvable candidate on the head; already-replaced items are skipped; errors ws.*, cand.*.
- Never approves, decides or calls a provider.
