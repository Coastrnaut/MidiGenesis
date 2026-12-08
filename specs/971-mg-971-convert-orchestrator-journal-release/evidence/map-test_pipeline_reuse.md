old: tests/r6/pipeline/orchestrator/test_pipeline_reuse.py assertions: 7 new: tests/r6/pipeline/orchestrator/pipeline.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 33 | registered runner runs of E81 and E82 exit 0 (setup) | reuse | REU-001 | exact |
| 46 | dry-run: E81 reuse, E82 run with reason `reuse key differs: scripts_r6_sha256` | reuse | REU-002 | exact |
| 52 | pipeline run exit 0, complete | reuse | REU-003 | exact |
| 55 | E81 reused, no E-81 folder, matched keys == evidence.REUSE_KEY | reuse | REU-004 | equivalent |
| 58 | E82 ran, rerun_because names scripts_r6_sha256, result.json written | reuse | REU-005 | exact |
| 60 | committed results byte-identical (sha256 per file) | reuse | REU-006 | exact |
| 64 | --rerun-all re-runs both | reuse | REU-007 | exact |

Equivalent row: REU-004 compares the matched key names with a hand-written copy of evidence.py REUSE_KEY (entry_sha256, evidence_source_commit, preset, compiler, seeds, fixture_set_sha256, driving_commit, scripts_r6_sha256, runner_version); the old file imported the tuple. The registered runs use the runner `run_experiment.py` as a subprocess (T4), as before.
