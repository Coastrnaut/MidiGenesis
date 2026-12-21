# Contract: findings support, whole-song findings, channel overflow fix (MG-2243)

## Findings view (core)
- Each `AgentFinding::text()` = "<severity statement>; support: <supportText()> - <role> ..." (the rest as MG-472).
- `NavigationTarget::wholeSong` and its text as in data-model.md.

## Findings panel (GUI)
- Columns: Severity, Support, Role, Where, Explanation, Source (Support is column 1).
- Enter or double-click on a whole-song row: no `navigateRequested`; status "This finding is about the whole song; the view stays where it is."; `lastTarget()` is null.
- No new shortcut; the column header is the accessible name.

## Fix list (core)
- `fixedCodes()` contains `mgl.arr.too_many_tracks` (15 codes).
- `computeFix` for it on MGL text with a TRACK line and no CHANNELS statement: one fix as in data-model.md; otherwise nullopt.
