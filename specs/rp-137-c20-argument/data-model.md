# Data model: Argument node C20

Parent: `specs/rp-002-argument-nodes/data-model.md`.

- **Node C20** (`docs/lab/paper/argument-nodes/C20.md`): heading `### C20 (RP-137) - <short title>`; six bullet fields
  in order: **Claim (final)**, **Warrant**, **Qualifiers**, **Strongest counterargument** (with **Response**),
  **Experiments**, **Edges** (dated note 2026-12-03, convergence T048: was "Edges (proposed)"; relabelled by T046, every edge reciprocated); then **Check:** line. Field word total at most 275.
- **Edge**: to-claim, relation (supports | depends on | qualifies | qualified by | related to | same pillar),
  one-clause justification, status (confirmed | flagged for the lead).
- **Trace row** (`trace.md`): sentence id, field, statement, source type (matrix link | counterarguments entry |
  red-team finding | X result | deviation), source locator, provisional (yes/no).
- **Red-team answer row** (`trace.md`): finding id, reason, red-team verdict, answer type, evidence, where answered
  (node field or lit/C20.json via the lead).

States: pending → written (implemented, blocked on RP-157 or awaiting check) → closed (after all red-team findings
answered and the lead's adversarial check).
