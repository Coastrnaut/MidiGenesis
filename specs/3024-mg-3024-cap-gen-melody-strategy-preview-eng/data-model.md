# Data Model: MG-3024 (`mg.strategy_response/1`)

- schema, strategy, version, role, bars, start_bar (0), verdict (flat | responsive | unknown), lines[].
- line: name (setting name or "seed"), tried (numbers), outcome (changed | unchanged | single_value | failed | by_design), code (error code when failed, else absent).
- Role list form: schema, role, strategies[] (each the object above).
- Verdict: responsive if any counted line changed; else unknown if any failed; else flat. by_design and single_value lines are not counted.
