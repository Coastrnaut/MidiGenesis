# Contract: `target check` v4 gate refusals

- `v4.gate[i].status` is never `not_measured`; a gate the rules do not configure is `not_configured` (no refusal);
  an unmeasured configured gate is `{"status": "fail", "detail": "<reason>_not_measured"}`.
- `v4.reasons` lists `<reason>_not_measured` for each; `v4.gate_value` 0; `v4.chart` 0; exit 5.
- `target score` is unchanged; `v1` rows never refuse; `editGates` refuses nothing else but fails case b exactly as the
  check does (`gate_term` status fail, reason `gate_term_not_measured`, `zero: true`). Schema `mg.target.check/1`.
- Research §25: `v1.gate[gate_term].not_measured` and `v4.gate[gate_term].not_measured` (present only when non-empty)
  list `{"metric": id, "v1": number|null}` for unknown gate terms. A term unknown in the parent never refuses; known in
  the parent and unknown in the edit gives `gate_term_not_measured`; unknown in the parent and outside the band in the
  edit gives `gate_term` with a detail entry of kind "outside the band (not measured in the parent)".
- A no-op check (every credited family value equal to the parent's) has `v4.graded == v1.graded` and
  `v4.chart == v1.chart` bit for bit when the gate value is 1.
- Research ruling 2026-12-20: a gate_term row whose parent measures none of the gate terms carries
  `"gate_terms_all_unmeasured": true` (only when true). Text output of `target check` adds, per side, a line
  `<side> chart.gate.gate_term not measured: <metric> (parent: measured|not measured)... [gate_terms_all_unmeasured]`.
