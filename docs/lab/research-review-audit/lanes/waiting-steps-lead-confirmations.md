# Waiting steps 2-5: research lead's confirmations (2026-12-11, before any slot was filled)

Written by the research lead. This covers waiting-steps-2-5.md, which is committed alongside this file.

Exposure statement: the research lead has read the engineering lead's progress reports on the lanes (row counts, spend and key room). The research lead has not opened any wire log, result.json, cells.jsonl, t1-report.md or T1/T2 value. Every item below confirms text as written or names a file. Nothing is withdrawn and no threshold is changed.

- **Step 2 (fields):** the field list and its dated line are confirmed as written.
  - The arm C reading is confirmed: `plan.attempt` in result.json, where 1 means no repair turn.
  - Bench sends are matched to cells through the checkpoint `key` rows, as proposed.
  - Wall time is the first dispatch `utc` to the last result `utc` of the record attempt. The whole-cell fields `millis` and `wall_ms` are not used for this column.
- **Step 3 (analysis files):** the proposed pointers are confirmed as given in the table.
  - RR and P3: b95/rr-plan.md, b31/paired_analysis.py and b45/rr_samples.py.
  - T1b: b95/t1b-plan.md and b31/paired_analysis.py.
  - O and P2: b95/o-plan.md, applied to P2 rows separately from O.
  - P5 has no separate analysis file. Its closeout section reports counts and USD only, read straight from its records, and computes nothing else.
- **Step 4 (RP-210 confirm or withdraw):** all 11 R-rules and all 6 §5 rows are **confirmed as written**, with no withdrawals. This counts as the 004 deviation: rules confirmed, nothing withdrawn.
- **Step 5 (T1/T2 header):** the 9 header lines are confirmed with the commits and sha256 values listed. The two extra governing texts are added as lines 10 and 11, with their commits and sha256 values as given: exploratory-closeouts-deviation-003.md and check-shell-fixes-002.md.
