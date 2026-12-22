# Contract: system rebase of waiting candidates (MG-2013 AC-1)
- `ApprovalInboxActions::rebaseWaiting()`: one ReplacementPreview per stale, unreplaced Patch item; Offered = approvable candidate on the head; Refused = reasons recorded, item stays stale; repeat runs store nothing. Never decides or calls a provider. Errors ws.*, cand.*.
