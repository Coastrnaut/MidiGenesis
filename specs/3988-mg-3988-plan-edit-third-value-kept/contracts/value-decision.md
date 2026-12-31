# Contract: which value a differing field gets

- `applyPlanValueDecisions(draft, divergences, decisions)` returns the draft with the used values and completes `decisions`, by the table in [data-model.md](../data-model.md). Applying it to its own result with the same boxes changes nothing.
- The line and the status texts are those of FR-007 and FR-008 in [spec.md](../spec.md), word for word.
- `studio song create`: `plan.decisions` keeps its members; `value` appears only with `editor_value`.
- Box names: `planValueChoice_tempo`, `planValueChoice_meter`, `planValueChoice_key`.
