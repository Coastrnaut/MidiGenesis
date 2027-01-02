# Quickstart: MG-2085

From a built tree: `ctest --preset agent-ninja-release -R "^evidence\.(sealed_(equiv_run|prereg_entry|prereg_script)_refused|status_guard_(sealed|paid|single|list|malformed)|run_all_named_sealed_refused)$"`

Expected: 9 tests, all passed.
