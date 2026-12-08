old: tests/r6/pipeline/resume/test_journal_torn_record.py assertions: 8 new: tests/r6/pipeline/resume/journal_torn_record.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form). Helpers of resume_common.py (reference, killed, resume) are setup: journal_common.h (reference failures are reported under JxX-000).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 37 | torn last record resume exit 0, complete | torn | JTR-001 | exact |
| 39 | resume.json torn line = record count, reason = how | torn | JTR-002 | exact |
| 41 | a torn deviation in resume.json | torn | JTR-003 | exact |
| 43 | `torn last journal record` in run.log | torn | JTR-004 | exact |
| 45 | only the bundle stage re-runs | torn | JTR-005 | exact |
| 47 | content root equals the reference | torn | JTR-006 | exact |
| 56 | damaged middle record: exit 0, stale_journal | middle | JTR-007 | exact |
| 58 | damaged middle record: run folder unchanged | middle | JTR-008 | exact |
