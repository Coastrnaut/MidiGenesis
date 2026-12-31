# Contract: an MG-1134 records folder as NE5' reads it

The commands, exit codes, report and refusal codes of MG-1149 stay. Arm names other than `GEN` and `P+` are refused.

## Verdict on one planted difference

| Folder | Q10 | Cause | Failure |
|---|---|---|---|
| true, any of the three forms | 1 | none | none |
| exported note that no answer holds | 0 | model | `non_qualifying_origin`, `unattributed:no_match` |
| answer note missing in the export | 0 | model | `multiset_differs` |
| end off the overlap rule | 0 | model | both of the above, flag `product_defect_exporter` |
| transform left out of the sidecar | 0 | instrument | `wrong_chain` |
| tool copy called `model_direct` | 0 | instrument | `wrong_cause` |
| check-built answer with one proof missing | 0 | instrument | `wire_mismatch` |
| wire record missing for one window | 0 | instrument | `missing_wire`, nothing else |

## Check-built answer

Passes the record check when all hold: sha256 of the kept bytes = `response_sha256` of the answer; the wire record of its request has `success` true and a hash; `from_check` >= 1; arm is not
`P+`; `receipts.jsonl` has a line with tool `window_check_draft`, the same `window` and `draft_state` `current`.
