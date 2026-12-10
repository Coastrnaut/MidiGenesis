# Quickstart: MG-1004

Prerequisite: the slot build tree is configured and mg_repo_check is built (through the build token).

1. Produce the list: `ctest --test-dir build/windows-msvc-ninja -C Release --show-only=json-v1 > <tmp>/ctest.json`.
2. Check the table: `mg_repo_check dispositions --root . --tests <tmp>/ctest.json`; expect `dispositions: OK (318
   tests, ...)` and the NO-MUTATION count.
3. Self-tests: `mg_repo_check dispositions --self-test`, `mg_repo_check run-honesty --self-test`.
4. CTest (test token, `-j 4 --timeout 900`): `ctest --preset agent-ninja-release -R
   "^governance\.r8_(dispositions|oracle_isolation|run_honesty)"`; expect 5 passed; the oracle driver's planted
   refusals and the honesty failure records under `build/.../governance/r8_run_honesty/` remain for inspection.
