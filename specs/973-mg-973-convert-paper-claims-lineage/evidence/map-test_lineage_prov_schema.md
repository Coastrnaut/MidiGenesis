old: tests/r6/paper/lineage/test_lineage_prov_schema.py assertions: 6 new: tests/r6/paper/lineage/lineage_prov_schema.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py lineage)

Counting rule (MG-970 research R6): one site per `f.append` call, a loop body counted once, plus the setup that raised in make_run (row setup); 6 sites in the spec inventory, 7 rows. Subject: `mg_evidence lineage write|check` and `bundle write` run as subprocesses; the PROV-JSON validator is the independent copy in lineage_common.h. T3: every row exact; the planted relation, the planted section and the expected `structure` reasons copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 22 | make_run raised when the fixture copy or the bundle failed | setup | LPS-000 | exact |
| 25 | write: exit 0 | write | LPS-001 | exact |
| 28 | {n} records (3) | write | LPS-002 | exact |
| 31 | {name}: every validate_prov problem | validator | LPS-003 | exact |
| 33 | {name}: prov prefix missing (http://www.w3.org/ns/prov#) | write | LPS-004 | exact |
| 44 | {name}: the test validator accepts the planted defect | validator | LPS-005 | exact |
| 50 | check of planted defects: exit 0, lineage_broken, T1 and T2, reasons start with structure | check | LPS-006 | exact |
