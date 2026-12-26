# Quickstart: MG-4935

1. Build `mg_repo_check`.
2. `ctest --preset agent-ninja-release -R "^backlog\.mg_4935\."`: 1 test, passes in at most 10 s.
3. Apply the plant that ignores a wrong hash, build, run again: the test fails and names the changed song.
4. Apply the plant that opens the seal row with `--main`: the test fails, because the copies have no such file.
