# Quickstart: MG-4916

```text
cmake --preset agent-ninja-release
cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests mg_qt_tests mg_studio_tests
ctest --preset agent-ninja-release -R "^(core\.(second_writers|shared_log|factory_watch|factory_interleave|factory_run|factory_drills)|test_mg4916_key_file_two_writers|test_key_file|test_experiment_monitor)$" --timeout 900
```

Expected: `second_writers_check: OK`, with 800 lines for each log and 20 of 20 races for the stall entry and for going back.

By hand: open the experiment monitor on one older result folder in two windows, go back in both. The second one says that the selection has changed.
