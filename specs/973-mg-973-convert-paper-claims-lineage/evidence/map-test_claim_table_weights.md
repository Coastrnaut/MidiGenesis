old: tests/r6/paper/claims/test_claim_table_weights.py assertions: 11 new: tests/r6/paper/claims/claim_table_weights.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py claims)

Counting rule (MG-970 research R6): one site per `expect` call, a loop body counted once, plus the `expect` helper itself (the spec inventory's 159-site count includes it); its row is the collector id, which also fails on setup errors. Subject: `mg_evidence claims holm|table` run as a subprocess on planted roots from tests/r6/hb/hb_claims_root.h (the old side ran `evidence.py claims`, ported in MG-911). T3: every row exact; conditions, reason strings, tolerances and expected values copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 16 | the expect helper: failures collected, OK printed only when none failed | collector | CTW-000 | exact |
| 25 | table without a family table: exit 3 | table | CTW-001 | exact |
| 28 | every outcome listed (support, null, contrary, not_run, not_estimable) | table | CTW-002 | exact |
| 32 | every listed entry has the seven keys | table | CTW-003 | exact |
| 37 | status in the Markdown row | markdown | CTW-004 | exact |
| 41 | entry row holds weight, outcome, family | markdown | CTW-005 | exact |
| 44 | float adjusted p in .6g in the row | markdown | CTW-006 | exact |
| 45 | support rule in the row unless null | markdown | CTW-007 | exact |
| 47 | Markdown reasons equal the JSON reasons | markdown | CTW-008 | exact |
| 50 | second write identical | determinism | CTW-009 | exact |
| 51 | no CRLF in output | determinism | CTW-010 | exact |
