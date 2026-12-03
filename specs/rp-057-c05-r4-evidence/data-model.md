# Data model: Evidence C05-R4

Base schema: `specs/rp-001-evidence-round2/data-model.md`. Additions:

- **Merged links (Cococo, AI Chains)**: all candidate fields, `revision: 3`, `merged_from: "scout-hci"`; AI Chains
  `directness` changed from "direct" to "indirect" with the change noted in `limitations`; Cococo `entailment` names the
  analogy to stored traces.
- **Merged contrary (AGDebugger)**: work_key, title, locator, finding, `bearing`, cache fields, `revision: 3`,
  `merged_from: "scout-hci"`.
- **Screening rows**: 4 rows with claim_reason C05-R4 (HaLLMark exclude; AGDebugger include as contrary).
- Constraint: C05-R4 links <= 5.

State: candidate → verified → merged (unreviewed) | dropped (logged).
