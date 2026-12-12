# Quickstart: MG-1218

`ctest --preset agent-ninja-release -R test_real_validation_cli --timeout 900`: mock tool_use run with a checkpoint,
rerun (all loops replayed, zero processes), remove the first `loop_answer` and rerun (that loop uncertain, nothing
started), resume with the other backend (exit 2), `--attempt 2` recorded.
