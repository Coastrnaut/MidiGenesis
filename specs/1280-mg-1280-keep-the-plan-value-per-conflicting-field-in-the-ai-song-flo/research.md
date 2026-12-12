# Research (MG-1280)

## Decision 1: checkboxes in the step panel

- Decision: one QCheckBox per conflicting field in a container under the status label, visible only at review.
- Rationale: per-field, off by default (brief kept), keyboard reachable, text shows both values (no colour-only cue).
- Alternatives: a modal dialog (rejected: interrupts the flow, MG-585 style is inline); a combo per field (more clicks).

## Decision 2: decide with the MG-674 core API

- Decision: `planValueDecisions(proposal divergences, checked)` then `applyPlanValueDecisions(draft, decisions)`, and
  `adoptAndStart(attempt, draft, checked, ...)` so the adoption record holds the decisions.
- Rationale: same record shape as `studio song create --accept-plan-value` (MG-1279) and MG-674 tests.

## Decision 3: choice beats the Plan editor value

- Decision: decisions are applied to the draft after it is read from the editor, so a ticked field takes the plan value
  and an unticked conflicting field takes the brief value.
- Rationale: clarification 2; the conflict decision is explicit, the editor is free text.

## Decision 4: lifetime

- Decision: choices are rebuilt on every new proposal and cleared on reset/adoption; not stored across reopen.
