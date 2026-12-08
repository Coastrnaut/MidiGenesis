old: tests/r6/pipeline/resume/test_journal_kill_points.py assertions: 6 new: tests/r6/pipeline/resume/journal_kill_points.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form). Helpers of resume_common.py (reference, killed, resume) are setup: journal_common.h (reference failures are reported under JxX-000).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 32 | --shard must be K/N with 1 <= K <= N | args | KPT-006 | equivalent |
| 41 | reference run lists every kill point kind | census | KPT-001 | exact |
| 49 | each run paused at its chosen point | census | KPT-002 | exact |
| 53 | each resume exits 0, complete | census | KPT-003 | exact |
| 55 | each resumed content root equals the reference | census | KPT-004 | exact |
| 76 | the two tools' reference content roots agree | census | KPT-005 | equivalent |

Equivalent rows: KPT-006 prints a FAIL line and exits 1 (the old file raised SystemExit with the message, exit 1). KPT-005 as JRS-016 (second planting instead of the second tool). The 56 drawn points come from tests/r6/hb/pyrandom.h (CPython random.Random reimplemented test-only); its self-check KPT-SC-1..5 against evidence/pyrandom-draws.txt runs first and fails the program on any mismatch, so the chosen points equal the old ones for any label count.
