# Contract: omitted-target baseline (MG-2632)

CLI: `studio adherence --plan PLAN [--brief BRIEF] (--score|--input|--project) --baseline --json` -> `result.baseline`.
MCP: `evaluate.adherence` with `plan` and `baseline: true` -> `instrument.baseline` (without `plan`, `baseline` is ignored: there is no instrument report).

`baseline = {defaults: {tempo: 120, metre: "4/4", key: "C major"}, note, fields: [{part, field, requested, default,
target_is_default, pass}], attainment: {given, passed, given_beyond_default, passed_beyond_default}}`.

Without the flag the outputs are byte-identical to MG-668. The baseline never changes `outcome`, `failed_fields`,
`findings` or any field verdict.
