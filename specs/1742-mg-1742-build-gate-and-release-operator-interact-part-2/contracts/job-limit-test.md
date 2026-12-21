# Contract: CTest backlog.cap_0272.ac02_job_limit_in_presets

Command: `cmake -DROOT=<repo> -P tests/cmake/preset_job_limits_test.cmake`
- Pass: prints each checked preset with its limit, then `job limits in presets: OK`; exit 0.
- Fail: `FAIL: <problem>` lines, then FATAL_ERROR (non-zero exit), no OK line; also when a planted copy is accepted.
