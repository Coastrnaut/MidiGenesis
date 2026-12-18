# Quickstart: MG-1295

    ctest --preset agent-ninja-release -R "backlog\.cap_0009\." -j 1 --timeout 900

Expected: one line with the three notes1m figures, then `commit_undo_bench_check: OK`.
