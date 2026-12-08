old: tests/r6/pipeline/resume/test_journal_resume.py assertions: 16 new: tests/r6/pipeline/resume/journal_resume.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form). Helpers of resume_common.py (reference, killed, resume) are setup: journal_common.h (reference failures are reported under JxX-000).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 25 | the run paused at done:E81 + 1 | killed | JRS-001 | exact |
| 29 | resume exit 0, complete | killed | JRS-002 | exact |
| 31 | reused starts plan, E81; E82 re-run | killed | JRS-003 | exact |
| 33 | no runner start of E81 after `resume:` in run.log | killed | JRS-004 | exact |
| 35 | resumed content root equals the reference | killed | JRS-005 | exact |
| 43 | finished run resumed: every stage reused, none re-run | finished | JRS-006 | exact |
| 45 | finished run keeps its content root | finished | JRS-007 | exact |
| 55 | altered and noverify resumes exit 0 | altered | JRS-008 | exact |
| 60 | altered E-82 output: first_rerun E82 naming the file, rerun E82..bundle | altered | JRS-009 | exact |
| 62 | altered output restored, reference content root | altered | JRS-010 | exact |
| 65 | --test-no-verify reuses E82 and keeps the altered bytes | noverify | JRS-011 | exact |
| 69 | --test-no-verify: a fresh bundle has a different content root | noverify | JRS-012 | equivalent |
| 82 | registry change: first_rerun {plan, inputs differ}, every stage re-run | registry | JRS-013 | exact |
| 86 | --resume with --out, --dry-run or --rerun-all exits 2 | errors | JRS-014 | exact |
| 90 | --resume on an absent folder or one without a journal exits 3 | errors | JRS-015 | exact |
| 105 | the two tools' reference content roots agree | tools | JRS-016 | equivalent |

Equivalent rows: JRS-012 runs `mg_evidence bundle write RUN --out FILE` (old: `evidence.py bundle`, migrated in MG-910). JRS-016: the old file ran every case once per tool (evidence.py and `mg_evidence run-all`) and required equal reference roots; the converted test runs mg_evidence only (evidence.py's wrapper is MG-964's), and the same determinism is asserted by a second independent planting reaching the same reference content root.
