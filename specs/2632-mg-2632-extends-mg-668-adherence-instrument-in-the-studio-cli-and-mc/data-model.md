# Data model: MG-2632

## baseline (only with --baseline / baseline: true)
| Field | Type | Meaning |
|---|---|---|
| defaults | object | `{tempo: 120, metre: "4/4", key: "C major"}` |
| note | string | what the defaults are and that verdicts are unchanged |
| fields | array | one per given tempo/metre/key field: `{part, field, requested, default, target_is_default, pass}` (pass bool or null) |
| attainment | object | `{given, passed, given_beyond_default, passed_beyond_default}` over every given field of plan_vs_brief and score_vs_plan |

Rules: parts in order plan_vs_brief then score_vs_plan; fields in report order; a field with `given: false` is skipped;
`pass: null` counts as given, not passed; length and sections are never default-valued.
