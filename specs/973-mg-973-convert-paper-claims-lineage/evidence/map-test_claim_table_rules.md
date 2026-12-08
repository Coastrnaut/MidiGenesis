old: tests/r6/paper/claims/test_claim_table_rules.py assertions: 17 new: tests/r6/paper/claims/claim_table_rules.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py claims)

Counting rule (MG-970 research R6): one site per `expect` call, a loop body counted once, plus the `expect` helper itself (the spec inventory's 159-site count includes it); its row is the collector id, which also fails on setup errors. Subject: `mg_evidence claims holm|table` run as a subprocess on planted roots from tests/r6/hb/hb_claims_root.h (the old side ran `evidence.py claims`, ported in MG-911). T3: every row exact; conditions, reason strings, tolerances and expected values copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 14 | the expect helper: failures collected, OK printed only when none failed | collector | CTR-000 | exact |
| 25 | statuses follow the frozen rules (newly backed, contrary, null, not backed after Holm, untested) | statuses | CTR-001 | exact |
| 26 | every reason once, inventory order | statuses | CTR-002 | exact |
| 27 | before = column (e) | statuses | CTR-003 | exact |
| 29 | untested reason names its unrun members E08, E09 | statuses | CTR-004 | exact |
| 30 | unknown reasons [{entries: [E10], id: C09-R9}] | statuses | CTR-005 | exact |
| 33 | round level {count 1, threshold 6, met false, reasons [C01-R1]} | round | CTR-006 | exact |
| 35 | table stdout {claim_table_written, reasons 6, round_level} | round | CTR-007 | exact |
| 48 | changed rules: exit 5 naming claim-table-rules.md (holm and table) | rules | CTR-008 | exact |
| 49 | changed rules: nothing written | rules | CTR-009 | exact |
| 54 | stale family table: exit 5, other claim-table rules | rules | CTR-010 | exact |
| 55 | stale family table wrote no claim table | rules | CTR-011 | exact |
| 63 | a result family differing from the entry: exit 5 registry problem, nothing written | refusals | CTR-012 | exact |
| 67 | missing experiments file: exit 3 | refusals | CTR-013 | exact |
| 69 | unknown subcommand: exit 2 | refusals | CTR-014 | exact |
| 74 | repository: 80 reasons C01-R1..C20-R4, each once | repo | CTR-015 | exact |
| 75 | repository rules hash is the frozen one | repo | CTR-016 | exact |
