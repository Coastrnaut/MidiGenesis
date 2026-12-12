# Quickstart: MG-2739

Through the test token: `ctest --preset agent-ninja-release -R "^governance\.r6_no_python_tooling"` - both pass; the
self-test lists `deleted-returned-eng-support`, `deleted-returned-docs-lab`, `deleted-returned-allowed-tests`,
`deleted-returned-look-alike` as OK.

## Converge (2026-12-12, by reading only; no test or check program was run)

FR-001..005 and SC-001..003 are present in tools/repo_check/checks/no_python_tooling.cpp, trace.md and disposition.md:
0 new findings, no task appended. T004 stays open: the final test run is owed.
