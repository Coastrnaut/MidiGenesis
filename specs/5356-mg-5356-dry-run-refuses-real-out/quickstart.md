# Quickstart: check MG-5356

`real_validation` runs only inside CTest.

1. Build the Release preset (`mg_evidence_status_guard_test`, `test_real_validation_authz`, `test_real_validation_cli`, `mg_qt_tests`).
2. `ctest --preset agent-ninja-release -R "^evidence\.status_guard|real_validation_(authz|cli)|pause_names_songs_sent"`: all pass.
3. Every dry run of the experiments still ends as before: `ctest --preset agent-ninja-release -L evidence`.

Expected texts: [contracts/dry-run-folder.md](contracts/dry-run-folder.md).
