# Data model: MG-556

No new report fields (MG-552 report, MG-553 acceptance records).

- Acceptance `main_protected`: main head token and version count identical at every check; evidence lists the checks.
- Acceptance `draft_persists`: draft head token and the staged results (task, candidate, draft version) identical
  before closing and after reopening, and draft versions = starting versions + staged results.
- MOCK steps: method `mock`, zero interactions, detail starts with "MOCK agent (scripted, no provider)".
