old: tests/r6/paper/claims/test_family_holm_once.py assertions: 17 new: tests/r6/paper/claims/family_holm_once.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py claims)

Counting rule (MG-970 research R6): one site per `expect` call, a loop body counted once, plus the `expect` helper itself (the spec inventory's 159-site count includes it); its row is the collector id, which also fails on setup errors. Subject: `mg_evidence claims holm|table` run as a subprocess on planted roots from tests/r6/hb/hb_claims_root.h (the old side ran `evidence.py claims`, ported in MG-911). T3: every row exact; conditions, reason strings, tolerances and expected values copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 13 | the expect helper: failures collected, OK printed only when none failed | collector | FHO-000 | exact |
| 33 | holm exits 0, outcome family_table_written | holm | FHO-001 | exact |
| 37 | families [C01-R1, C01-R2] | holm | FHO-002 | exact |
| 40 | C01-R1 m 3 | holm | FHO-003 | exact |
| 42 | C01-R1 adjusted p equal the reference Holm within 1e-12 | holm | FHO-004 | exact |
| 43 | reference Holm values 0.03, 0.06, 0.06 | holm | FHO-005 | exact |
| 44 | rule holds only below 0.05 [True, False, False] | holm | FHO-006 | exact |
| 46 | C01-R2 m 3 (the preregistered count) | m | FHO-007 | exact |
| 47 | named p = 1 members E05, E06 | m | FHO-008 | exact |
| 48 | unrun members counted with p = 1 (0.01, 1.0, 1.0) | m | FHO-009 | exact |
| 49 | run member adjusted = 3 x raw | m | FHO-010 | exact |
| 51 | instruments or family-less entries in no family | m | FHO-011 | exact |
| 53 | round level m 6, threshold 6 | round | FHO-012 | exact |
| 55 | round-level Holm equals the reference | round | FHO-013 | exact |
| 57 | second write identical | determinism | FHO-014 | exact |
| 58 | result files unchanged | determinism | FHO-015 | exact |
| 68 | stats.holm calls [3, 3, 6] (residual_family_holm_once.py, copied verbatim) | residual | FHO-016 | exact |
