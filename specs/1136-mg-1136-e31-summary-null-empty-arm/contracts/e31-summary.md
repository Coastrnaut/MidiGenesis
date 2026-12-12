# Contract: E31 summary fields (mg_evidence entry analyze --entry E31)

| Field (below `secondary`) | Empty arm | Arm with values |
|---|---|---|
| order_percentile.B_classic_v1 / C_classic_v1 / A_chosen | null + no_source entry | mean, bytes unchanged |
| conformance.<arm>.relations_pass | null + no_source entry | mean, bytes unchanged |
| conformance.<arm>.duplicate_flags_per_album | null + no_source entry | mean, bytes unchanged |
| evaluations_used.A | null + no_source entry | mean, bytes unchanged |

`conformance.json` carries the same per-arm values (null for empty). `no_source` is absent when nothing is empty.
Applies to both the `not_estimable` and the estimated outcome.
