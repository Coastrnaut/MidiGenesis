# Quickstart: MG-1742

Run: `cmake -DROOT=. -P tests/cmake/preset_job_limits_test.cmake` or
`ctest --preset agent-ninja-release -R "^backlog\.cap_0272\.ac02_job_limit_in_presets$"`.
Expected: 2 build and 7 test agent presets listed with 8, both planted copies refused, `job limits in presets: OK`.
