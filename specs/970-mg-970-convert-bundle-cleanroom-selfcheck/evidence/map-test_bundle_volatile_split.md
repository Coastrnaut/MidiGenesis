old: tests/r6/pipeline/bundle/test_bundle_volatile_split.py assertions: 9 new: tests/r6/pipeline/bundle/bundle_volatile_split.cpp
guard: old=if(Python3_FOUND) new=if(Python3_FOUND) and if(TARGET mg_evidence) (recorded guard change: the converted programs need the mg_evidence target; the old form ran evidence.py)

Counting rule (MG-970 research R6): one site per `f.append` (or failing `PP.report`) call in the old file, a loop body counted once. Subject: `mg_evidence bundle write` and `run-all` run as subprocesses. The volatile key names and the ISO 8601 and
absolute-path patterns are hand-written constants in the new source (the old side imported evidence.VOLATILE_KEYS,
evidence.ISO and evidence.ABS from the subject).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 36 | no content entry (fixture and planted bundle) holds a volatile key, an ISO timestamp or an absolute path | scan | BVS-001 | equivalent |
| 39 | environment.json has a host and the environment part holds raw/run.log | scan | BVS-002 | exact |
| 42 | environment.json runtime block has exactly crt_mode, job_desktop, math_runtime, note, ucrtbase and a math_runtime | scan | BVS-003 | exact |
| 61 | the planted mg_job_run fallback line is recorded as job_desktop "fallback:planted reason" | fixture | BVS-004 | exact |
| 65 | the nested probe pid is absent from content/summary.json and 4242 in environment/raw/summary.json | fixture | BVS-005 | exact |
| 67 | the raw E-81 manifest keeps started_utc | fixture | BVS-006 | exact |
| 72 | the planted run-all exits 0 and writes bundle.zip | planted | BVS-007 | exact |
| 78 | raw manifests of E-81, E-82, E-83 keep started_utc and ended_utc | planted | BVS-008 | exact |
| 80 | journal.jsonl is in environment/raw and not in content | planted | BVS-009 | exact |

Equivalent row: BVS-001 uses the hand-written constants (the same 19 key names and the same two patterns, as
std::regex ECMAScript) instead of the subject's own module attributes, and reads the zip with hb_zip.
