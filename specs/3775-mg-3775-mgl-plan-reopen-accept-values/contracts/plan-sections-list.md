# Contract: "Plan sections" list (MG-3775)

- Control: read-only list `aiSongPlanSections` in the Compose with AI step tab, accessible name "Plan sections".
- Visible only when the flow is at generate or approve with an adopted plan.
- One row per plan section, in plan order: `<label>: bars <from>-<to> - <state>`.
- Rows are read again on reopen, after approval and when the composer session reports a change.
- The plan card shows the adopted plan with the source "the approved plan".
