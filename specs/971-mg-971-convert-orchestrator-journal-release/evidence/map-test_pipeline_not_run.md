old: tests/r6/pipeline/orchestrator/test_pipeline_not_run.py assertions: 7 new: tests/r6/pipeline/orchestrator/pipeline.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 23 | run exit 0, outcome complete | run | NRN-001 | exact |
| 25 | exactly one status per entry (4) | run | NRN-002 | exact |
| 29 | E86/E87 not_run with reason cost_class_<cost> | notrun | NRN-003 | exact |
| 31 | no runner or song folder for a non-offline entry | notrun | NRN-004 | exact |
| 33 | E85 blocked_by [E86] | run | NRN-005 | exact |
| 35 | E81 ran | run | NRN-006 | exact |
| 39 | dry-run decisions run/blocked/not_run/not_run | dryrun | NRN-007 | exact |
