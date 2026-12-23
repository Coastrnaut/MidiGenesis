# Research: MG-3044

- Decision: read "metric.status" as the lead lookup state of the batch. Rationale: the only place where "no match", "missing" and "invalid" collapse today (metrics_batch.cpp:90-91,105-106; unmapped songs silent); smallest testable reading. Alternative: per-metric status cells (they already separate "known", an unknown reason and "not scored").
- Decision: keep the existing reason text and prefix; insert the state word. Rationale: existing tests and readers match the prefix; range_profile reads only ok rows.
- Decision: "missing" decided by the command (it knows a map was given). Rationale: core sees an empty value for both "no map" and "no line".
- Decision: ambiguous names are "invalid". Rationale: the name does match, but the pick cannot be made.
