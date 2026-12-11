# Handoff to the engineering lead: receipts owed for the F0 rows (RP-200)

From research (RP-200 feature agent), 2026-12-10 EST. This is a brief, not a change: research edits no src/, tests/,
tools/, scripts/, CMake or MG specs/. Each receipt is a committed file named by path, commit and sha256, produced under
the common run conditions where marked RC (exact candidate binary hash in the receipt, mock provider, zero sends).
Expected values in full: `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`.

| Predecessor | Rows | Receipt to deliver | Expected value (short) | Reviewer role |
|---|---|---|---|---|
| MG-1145..1147 (GEN adapter, B2) | 1, 2 | census JSON per role; adapter context test log | planted over-cap/hidden-state/write-capable/prior-cell tools refused; D-minor window gives D-minor, replay identical; RC | EL, RT, Q9R |
| MG-1133 | 3, 4 | ctest log with spy counts; never_ends test log | identical bytes both arms, P+ no-tools spy 0; exactly 3 sends, no N+1; RC | EL, RT, ST |
| MG-1101 | 4, 5 | dated official contract + offline payload test log (or owner probe receipt) | contract matches pinned version; probe only with owner authorisation, <= 0.01 USD from V | ST, RT |
| MG-1127 | 6 | ctest log + wire.jsonl | crossing refused before send; U accepted, U - 1 micro short refused; next song unaffected; RC | ST, RT, EL |
| MG-1150, MG-1151 (NE6', B4) | 7 | journal test logs | kill/crash/restart/contention keep the 2U hold; 0 double reservations; RC | ST, RT, EL |
| MG-1079 | 8 | spec scope note + journal log | hold, settle once, 0 frees, 0 resends; RC | ST, RT, EL |
| MG-1153 (B6) | 9 | offline tokenizer report | E >= billed on every row | ST |
| MG-1148, MG-1149 (NE5', B3) | 10 | checker report | 20/20 planted cases caught; no mg_core link | oracle-independence reviewer, ST |
| MG-1134 (incl. AC H1-H5, B7) | 10, 11, 12 | lineage sidecar report; result.json negative log; H1-H5 ctest log | negatives fail closed; remaining windows not_attempted, Q = 0, 0 sends after halt; RC | Q9R, ST, RT |
| MG-1096 (preds 1056, 1066, 1073, 1060, 1041, 1077, 1092, 1045) | 13 | ledger pass record from a gate | gate id and manifest path | RT, PM |

Please name each receipt (path, commit) to research when it lands; a non-writer reviewer records the verdict.
