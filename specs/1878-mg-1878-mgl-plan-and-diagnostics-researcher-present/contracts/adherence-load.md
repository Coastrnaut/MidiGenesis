# Contract: adherence by constraint load (MG-1878)

`Json mg::analysis::adherenceByConstraintLoadJson(const std::vector<Json>& reports)`; schema
`kAdherenceLoadSchema = "midigenesis.adherence_load/1"`. Pure and deterministic; reads only. See data-model.md.

- A field counts as given when `given` is true; as passed when also `pass` is true (null pass: given, not passed).
- Load part: `plan_vs_brief` when present (an object), else `score_vs_plan`.
- A report with load 0 gets a row at load 0 with rate null and never counts as all passed.
- No CLI or MCP surface in this part.
