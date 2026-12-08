old: tests/r6/pipeline/selfcheck/test_selfcheck_preflight.py assertions: 11 new: tests/r6/pipeline/selfcheck/selfcheck_preflight.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. Subject: `mg_evidence selfcheck --phase pre` and `run-all` run as subprocesses on a planted root with a planted
evidence-build record (tests/r6/hb, selfcheck_common.h); the outbound probe child stays a Python fixture run by the
subject (T4). Option spelling: the old `evidence.py selfcheck --test-probe-cmd` is `mg_evidence selfcheck --probe-cmd`
(run-all keeps `--test-probe-cmd`).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 28 | clean preflight: exit 0, outcome pass, checks in the order entry_hashes, fixture_manifest, evidence_build, outbound_probe | pre | SPR-001 | exact |
| 32 | entry_hashes observed {"problems": 0, "stale": []} | pre | SPR-002 | exact |
| 34 | fixture_manifest observed sha256 is the LF sha256 of the planted manifest | pre | SPR-003 | exact |
| 38 | evidence_build observed exactly midigenesis and midigenesis_studio_core, each an object with sourceCommit | pre | SPR-004 | exact |
| 40 | outbound_probe observed {"violations": 0} | pre | SPR-005 | exact |
| 43 | selfcheck-probe.json holds the probe samples | files | SPR-006 | equivalent |
| 45 | selfcheck.json written | files | SPR-007 | exact |
| 48 | selfcheck.json holds no "Users" and no "duration" | files | SPR-008 | exact |
| 51 | development preflight: mode dev, evidence_build not failed | dev | SPR-009 | exact |
| 54 | an unstartable probe command fails exactly outbound_probe | dev | SPR-010 | exact |
| 60 | run-all with a failing preflight: exit 0, selfcheck_failed, counts.ran 0, every entry not_run, no E-* folder | runall | SPR-011 | exact |

Equivalent row: SPR-006. The old subject's endpoint poller wrote interval_ms 100; the migrated subject runs the outbound
probe under the repository observer and writes its watch record (MG-908 FR-006, a recorded deliberate difference), so the
condition is the observer record's: samples taken (non-zero), no observer_error, an endpoints list.
