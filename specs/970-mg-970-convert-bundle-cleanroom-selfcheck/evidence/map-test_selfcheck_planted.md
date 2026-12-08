old: tests/r6/pipeline/selfcheck/test_selfcheck_planted.py assertions: 3 new: tests/r6/pipeline/selfcheck/selfcheck_planted.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. (recount 3: the failing `PP.report` of the clean run counts as a site; the spec's 2 counted only the f.append
calls). Subject: `mg_evidence run-all` and `selfcheck --phase all` run as subprocesses on a planted root
(selfcheck_common.h). The defect list and each expected check come from the sha256-pinned planted-report.json (rows in
order); the planting of each defect is hand-written in the new source. Not converted: writing the report (the old side
wrote a scratch copy, or planted-report.json with `--write-report`; a converted test never writes a pinned fixture).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 32 | the clean run exits 0 with selfcheck pass (else stop) | setup | SPL-004 | exact |
| 40 | mg_ledger beside the binaries, so the swapped-binary defect can be planted | setup | SPL-001 | exact |
| 91 | per row: exit 0, failed checks == [expected] (or none), outcome selfcheck_failed (pass for the clean run) | defects | SPL-002 | equivalent |

Equivalent row: SPL-002 loops over the rows of planted-report.json (defect name, expected_check) instead of the old
in-file list; the nine names and expected checks are the same, and a row without a planting fails. The outbound
defect passes the probe child with `--probe-cmd` (old `--test-probe-cmd`).
