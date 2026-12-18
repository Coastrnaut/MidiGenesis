# Data model: MG-3702

## official (verdict key, also on every scored batch row)

| field | type | meaning |
|---|---|---|
| reading | "official (decision 242: velocity_range held at O)" | label |
| chart | number | official CHART, 0..1, unrounded |
| raw_chart | number | the scorer's CHART for the step (equals scores.final.chart) |
| above_goal | bool | chart > 0.90 |
| status | "held at O" \| "not widened" \| "velocity_range absent" \| "not computed (O not checked)" \| "not computed (O not scorable: <reason>)" | how the term was treated; the last one without --parents (chart null, above_goal false) |
| term | "expression.velocity_range" | the only held term |
| vr_step, vr_o, vr_eff, weight | number or null | null when absent |
| o_registered | object | {checked: false, note} without --parents; {checked: true, id, parents, parents_sha256} when the contract's original is the title's registered parent (else the verdict is an error) |
| o_scorer_sha256 | hex | sha256 of the binary that scored O (the same binary that scored the step) |
| record_only | object | {decision_184, cap05}, never read by the verdict |

## record_only.decision_184
{label: "record-only", chart: raw, above_goal: raw > 0.90, grandfathered: bool, note: "grandfathered (decision 184)" or null}

## record_only.cap05
{label: "record-only", chart: raw - max(0, w*(vr_step - vr_o) - 0.005) (raw when absent), above_goal: bool}

State: the verdict's goal cause and witness margin "goal" read `official.chart`. Nothing else changes state.
