# Contract (MG-1260)

- `studio role run ROLE --task T --provider mock:<script>|replay:<audit> --session LABEL`: LABEL must exist, else exit 9
  `studio.budget.no_session`, nothing sent or staged. Each provider call is one ledger attempt (role = ROLE). Proposals
  record `budget_session` and `provider_attempts`.
- `studio proposals accept ID --base REV`: on `ws.service.stale` or `ws.merge.locked` (exit 7 as before) a refusal event
  is recorded; nothing else changes.
- `studio budget show [--session LABEL] --json`: every session object has `refused_proposals` (array, possibly empty)
  and `refused_proposals_total` (field names in data-model.md; each attempt counted once); `usage` unchanged.
