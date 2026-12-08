old: tests/r6/paper/claims/test_claim_table_no_instrument_backing.py assertions: 10 new: tests/r6/paper/claims/claim_table_no_instrument_backing.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py claims)

Counting rule (MG-970 research R6): one site per `expect` call, a loop body counted once, plus the `expect` helper itself (the spec inventory's 159-site count includes it); its row is the collector id, which also fails on setup errors. Subject: `mg_evidence claims holm|table` run as a subprocess on planted roots from tests/r6/hb/hb_claims_root.h (the old side ran `evidence.py claims`, ported in MG-911). T3: every row exact; conditions, reason strings, tolerances and expected values copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 21 | the expect helper: failures collected, OK printed only when none failed | collector | CNI-000 | exact |
| 36 | instruments do not back C01-R1 (untested) | instruments | CNI-001 | exact |
| 37 | instruments listed as description or check | instruments | CNI-002 | exact |
| 39 | family-less contrast does not move C01-R2 | instruments | CNI-003 | exact |
| 40 | family-less contrast role description or check | instruments | CNI-004 | exact |
| 41 | the family member still decides its own reason (measured: null) | family | CNI-005 | exact |
| 42 | a reason no entry targets stays untested with no entries | family | CNI-006 | exact |
| 44 | families [C01-R3] | family | CNI-007 | exact |
| 45 | instruments not counted at round level | family | CNI-008 | exact |
| 50 | SC-002 no reason newly backed without a rule-holding contrast member | sc002 | CNI-009 | exact |
