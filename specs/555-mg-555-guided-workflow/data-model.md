# Data model: MG-555

No new report fields (MG-552 report, MG-553 acceptance records).

- Acceptance `main_only_when_authorized`: main head tokens per step; evidence lists them.
- Acceptance `decisions_saved`: the decisions read after reopen (subject:choice:actor) equal
  `plan:approve:user, patch:reject:user, patch:approve:user, patch:reject:user` (the refused stale approval
  stores none).
- MOCK steps: method `mock`, counts all zero, detail starts with "MOCK agent (scripted, no provider)".
