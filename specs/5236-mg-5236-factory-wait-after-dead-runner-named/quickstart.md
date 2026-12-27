# Quickstart: checking MG-5236

1. Build `midigenesis_ws`, `mg_core_tests` and `mg_qt_tests` with the usual wrapper.
2. `ctest --preset agent-ninja-release -R "^cli\.factory_usage_lock_leftover$"`: green. On the code before the repair, part A is red.
3. `ctest --preset agent-ninja-release -R "usage_reader|factory_unsaved_two_jobs|factory_stop"`: green.
4. Search `src` for `setStaleLockTime`: only `src/qt/usage_lock.h` has it.
5. `cli.factory_unsaved_two_jobs` alone, 150 times: no red run, each under 60 seconds.
