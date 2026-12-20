# Data model

Gate row (unchanged fields): reason, code `chart.gate.<reason>`, status pass|fail|reported|not_measured, detail.
v4 side of a check: status not_measured never appears; an unconfigured gate (range, parse, gate_term, fault_rise) is
status not_configured; any other such row is status fail, detail "<reason>_not_measured", and
v4.reasons carries "<reason>_not_measured" in the fixed gate order.

Research §25 (FR-007): a gate row may carry `not_measured`, a list of {metric, v1} for gate terms the song (v1 side) or
the edit (v4 side) cannot measure; `v1` is the parent's value or null. Written only when the list is non-empty, and only
in `target check` and editGates output, never in `target score`. `gate_terms_all_unmeasured: true` marks a row whose
parent measures none of the gate terms (written only when true).
Gate term state (v4 side): parent unknown & edit unknown → named, not applied; parent known & edit unknown → named,
row fails with reason `gate_term_not_measured` (check and editGates alike); parent unknown & edit known → applied to the edit's band; both known → as before.
Credited GRADED (MG-3724): equals the parent's GRADED exactly when every credited family value equals the parent's.
