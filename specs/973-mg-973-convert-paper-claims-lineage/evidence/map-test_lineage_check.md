old: tests/r6/paper/lineage/test_lineage_check.py assertions: 12 new: tests/r6/paper/lineage/lineage_check.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form ran evidence.py lineage)

Counting rule (MG-970 research R6): one site per `f.append` call, the two sites of broken() counted once, one site per broken() call (the planted case ran), plus the raise of fresh() (row fresh); 12 sites as in the spec inventory. Subject: `mg_evidence lineage write|check` and `bundle write` run as subprocesses on the bundled fixture run (tests/r6/paper/lineage/lineage_common.h). T3: every row exact; planted edits, broken ids, reason substrings and exit codes copied verbatim.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 48 | usage or scratch folder (the old main had no usage; the temp folder was created by mkdtemp) | setup | LCK-000 | exact |
| 27 | broken(): exit 0 and outcome lineage_broken | broken | LCK-001 | exact |
| 29 | broken(): the broken ids are the wanted ones and each reason holds the wanted text | broken | LCK-002 | exact |
| 42 | fresh() raised when lineage write failed | setup | LCK-003 | exact |
| 53 | untouched: exit 0, outcome lineage_ok, records 3 | untouched | LCK-004 | exact |
| 57 | missing manifest: T2 and E-82/primary, 'missing E-82/manifest.json' | broken | LCK-005 | exact |
| 61 | edited record hash: T1, 'hash' | broken | LCK-006 | exact |
| 66 | changed result file: T1 and T2, 'hash' | broken | LCK-007 | exact |
| 73 | removed used relation: T1, 'incomplete' | broken | LCK-008 | exact |
| 77 | run without command lines: E-82/primary, 'incomplete' | broken | LCK-009 | exact |
| 79 | missing bundle is not exit 3 | exits | LCK-010 | exact |
| 81 | missing lineage folder is not exit 3 | exits | LCK-011 | exact |
