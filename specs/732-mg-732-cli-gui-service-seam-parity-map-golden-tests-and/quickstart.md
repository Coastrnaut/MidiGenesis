# Quickstart: MG-732
1. `mg_core_tests r6_cli_parity_check map <repo>` → `r6_cli_parity_check: OK map` with counts; `--write` regenerates docs/lab/reference/cli/parity-report.md.
2. Add a studio command without a map entry → the check prints `PARITY unmapped studio:<name>` and fails.
3. Tests: `ctest --preset windows-msvc-release -R "^(governance\.r6_cli_parity|cli\.r6_parity_execute|cli\.r6_parity_golden|cli\.r6_studio_repeat_identity)"`.
