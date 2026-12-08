old: tests/r6/pipeline/selfcheck/test_selfcheck_postflight.py assertions: 6 new: tests/r6/pipeline/selfcheck/selfcheck_postflight.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` and `selfcheck --phase post` run as subprocesses on a planted root (selfcheck_common.h).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 24 | clean run: exit 0, outcome complete, selfcheck pass | post | SPO-001 | exact |
| 27 | run-all selfcheck.json lists the four preflight then the four postflight checks in order | post | SPO-002 | exact |
| 30 | standalone postflight on the clean run: pass with the four postflight checks | post | SPO-003 | exact |
| 37 | without summary.json: exit 0, exactly results_complete failed, detail names "no summary" | killed | SPO-004 | exact |
| 45 | E82 recorded not_run with a reason and no folder: no failed check | skipped | SPO-005 | equivalent |
| 50 | absent folder exits 3, phase middle exits 2, preflight without binaries exits 2 | usage | SPO-006 | exact |

Equivalent row: SPO-005 writes the edited summary.json with sorted keys (hb::pyDumps) where the old side kept insertion
order (json.dumps indent 2); the subject reads it as JSON, so the order does not reach the verdict.
