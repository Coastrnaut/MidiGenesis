# Data Model: Seed notes, verse theme reuse and an independent bass line

- `ComposeRequest::reuseTheme` (bool, default false).
- `ComposeReport::notes` gains "section <label>: restates <earlier label> (theme reuse, N strong-beat notes re-fitted)".
- Seed note: plain string, empty for a measured seed-sensitive engine with an open policy.
