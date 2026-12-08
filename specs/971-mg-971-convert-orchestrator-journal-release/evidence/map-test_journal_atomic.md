old: tests/r6/pipeline/resume/test_journal_atomic.py assertions: 10 new: tests/r6/pipeline/resume/journal_atomic.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form). Helpers of resume_common.py (reference, killed, resume) are setup: journal_common.h (reference failures are reported under JxX-000).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 34 | at least 5 atomic writes in the reference | atomic | JAT-001 | exact |
| 40 | the run paused at the atomic point | atomic | JAT-002 | exact |
| 43 | target absent or complete after the kill | atomic | JAT-003 | equivalent |
| 45 | temporary file present after the kill | atomic | JAT-004 | exact |
| 49 | resume exit 0, complete | atomic | JAT-005 | exact |
| 51 | temporary file listed in removed, no *.tmp left | atomic | JAT-006 | exact |
| 53 | resumed content root equals the reference | atomic | JAT-007 | exact |
| 58 | partial: paused at done:E81 with an E-81 folder | partial | JAT-008 | exact |
| 64 | partial: E-81/ removed before the re-run (planted leftover gone) | partial | JAT-009 | exact |
| 66 | partial: resumed content root equals the reference | partial | JAT-010 | exact |

Equivalent row: JAT-003 judges a zip complete when its end-of-central-directory record is present in the last 65,557 bytes (what zipfile.is_zipfile checks) and a JSON target when it parses. The kill ends the process tree through the HA Session (job object / process group) instead of taskkill /F /T (spec drift note).
