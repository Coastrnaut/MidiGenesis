# Data Model: MG-1136

## Summary field (in result `secondary` and `conformance.json`)
- Type: number or null. Null when the arm contributed no value; otherwise the mean, written as before.

## secondary.no_source (array, optional)
- Present only when at least one summary field is null.
- Entry: `{"field": string (dotted path below secondary, e.g. "order_percentile.A_chosen",
  "conformance.B.relations_pass", "evaluations_used.A"), "n": 0, "reason": "no values for this arm"}`.
- Order: write order (conformance per arm in ARMS order, then order_percentile B, C, A, then evaluations_used A).
