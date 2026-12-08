# Quickstart: MG-963

Prerequisites: MG-950..952, MG-956..959 and MG-962 (`Report status: complete`) on main; a Release build with
mg_evidence and midigenesis_ws.

1. `ctest --preset agent-ninja-release -R "^governance\.r7_no_duplicate_checks$"` -> `r7_no_duplicate_checks: OK`.
2. `ctest --preset agent-ninja-release -R "^research\.r7_runner_slim$" --timeout 900` -> `r7_runner_slim: OK`; its log
   lists the M1 timings old vs new.
3. `ctest --preset agent-ninja-release -R "^(research\.r7_equiv_|research\.r6_e|governance\.r6_operator)" -j 8` -> all
   pass.
4. `ctest ... -R "^governance\.r7_thin_wrappers$"` -> report lists no logic site outside the client region except
   named exemptions.
5. `git diff main -- docs/lab/experiments scripts/experiments/frozen.json` -> empty (registration untouched).

All builds and ctest runs go through cmake/build_token.cmake at below-normal priority.
