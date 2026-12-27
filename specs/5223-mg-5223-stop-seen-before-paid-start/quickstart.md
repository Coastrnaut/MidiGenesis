# Quickstart: check MG-5223

Stand-in programs only; no model, no network.

1. Build `mg_core_tests`, `mg_qt_tests` and `midigenesis_ws` (agent-ninja-release, through the build token).
2. `ctest --preset agent-ninja-release -R "^(core\.factory_run|cli\.factory_stop_during_usage|cli\.factory_unsaved_two_jobs|cli\.factory_auto_usage)$"` through the test
   token. Expected: all green.
3. By hand, with the stand-in program: start `midigenesis_ws factory run ... --auto-usage --jobs 1` with a usage reading that waits, write the file `STOP` into the run
   folder, let the reading go on. Expected: nothing is sent, and the last lines are those of a run with a STOP file. See [contracts/start-rule.md](contracts/start-rule.md).
4. Without the repair (planted faults, only after the owner's yes): each fault in plan.md turns its test red.
