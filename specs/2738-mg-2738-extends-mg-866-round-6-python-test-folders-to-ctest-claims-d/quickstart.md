# Quickstart: MG-2738

Through the test token: `ctest --preset agent-ninja-release -R "^governance\.r6_repo_check_(batch_parity|helpers)$"`;
both pass; the helpers output lists `negative-coverage-clean`, `-input-error-clean`, `-missing`, `-selftest-only`, `-no-reason`, `-other-feature-clean` as OK.

## Converge (2026-12-12, by reading only; no test or check program was run)

FR-001..005 and SC-001..003 are present in tools/repo_check/checks/batch_parity.cpp and trace.md: 0 new findings, no
task appended. T004 stays open: the corrected planted cases are written, not run.
