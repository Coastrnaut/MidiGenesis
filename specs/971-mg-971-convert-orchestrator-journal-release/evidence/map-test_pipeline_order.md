old: tests/r6/pipeline/orchestrator/test_pipeline_order.py assertions: 13 new: tests/r6/pipeline/orchestrator/pipeline.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change; the old form fell back to evidence.py without the target)

Counting rule (MG-970 research R6): one site per `f.append` (or `raise SystemExit`) call in the old file, a loop body counted once. Subject: `mg_evidence run-all` (and `registry check|write`) run as a subprocess on planted roots built by tests/r6/hb (the old side ran evidence.py; MG-950 made `mg_evidence run-all` the migrated form).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 39 | --only E83 run: exit 0, complete, E81/E82/E83 ran | order | ORD-001 | exact |
| 44 | start E83 after both dependencies ended (run.log) | order | ORD-002 | exact |
| 46 | every summary entry has a songs block with index_sha256 | order | ORD-003 | exact |
| 49 | runner manifest.json present per entry folder | order | ORD-004 | exact |
| 53 | a studio CLI call in each attempts.jsonl | order | ORD-005 | exact |
| 26 | no home-directory path in plan.json and summary.json | order | ORD-006 | exact |
| 61 | five-entry run: run_failed, E84 failed, E85 blocked_by | order | ORD-007 | exact |
| 63 | summary entries in plan order | order | ORD-008 | exact |
| 66 | E84 keeps runner exit 7 and analysis_error reason | order | ORD-009 | exact |
| 70 | --jobs 5 exits 2 | order | ORD-010 | exact |
| 73 | run without binaries exits 2 | order | ORD-011 | exact |
| 76 | non-empty --out exits 3 | order | ORD-012 | exact |
| 79 | --only unknown entry exits 2 | order | ORD-013 | exact |

The home variants are the home folder as written, with forward slashes and with doubled backslashes (USERPROFILE on Windows, HOME on POSIX; the old file used Path.home()).
