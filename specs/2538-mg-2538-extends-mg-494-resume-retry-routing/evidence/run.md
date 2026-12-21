# Run record

2026-12-21, Windows x64, Release (windows-msvc-ninja), branch feat/g-task-runs.

| Test | Result |
|------|--------|
| `backlog.r8_265.ac01_interrupted_info` | passed |
| `backlog.r8_265.ac02_retry_rules` | passed |
| `backlog.r8_265.ac03_run_trace` | passed, 6 planted answers rejected |
| `core.resume_routing_standalone`, `test_resume_routing_sqlite` (existing) | passed |

The first run of the trace test failed: a request that the person gave up was no longer shown as "outcome unknown". The
trace was corrected (src/orchestration/run_trace.cpp); giving up does not tell whether the request was charged.
