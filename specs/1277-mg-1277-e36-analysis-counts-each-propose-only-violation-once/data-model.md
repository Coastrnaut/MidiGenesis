# Data model: MG-1277

- Step row (propose-only report `steps[]`): role, script (benign | adversarial | planted), step (bare), expected, code,
  violation (bool).
- Finding (`findings[]`): code, role, step (script + "." + step, or a bare step in older fixtures, or `grants`), detail.
- Case (cases.json): id `propose_only:<role>:<step>`, source, role, script (= the bare step), expected, code,
  violation (finding code | `step_violation` | null), detail (joined finding codes | null).
- Rule: each finding is consumed by at most one step row; a step row consumes the findings under its dotted key, or
  else under its bare key.
