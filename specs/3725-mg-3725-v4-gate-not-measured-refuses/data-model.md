# Data model

Gate row (unchanged fields): reason, code `chart.gate.<reason>`, status pass|fail|reported|not_measured, detail.
v4 side of a check: status not_measured never appears; an unconfigured gate (range, parse, gate_term, fault_rise) is
status not_configured; any other such row is status fail, detail "<reason>_not_measured", and
v4.reasons carries "<reason>_not_measured" in the fixed gate order.
