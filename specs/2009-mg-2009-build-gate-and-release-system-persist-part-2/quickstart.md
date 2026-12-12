# Quickstart

1. Build `mg_core_tests` (Release).
2. Run (deferred to the final test run): `ctest -R "^(core\.register_planner|governance\.r8_module_edges)"`. Expected: pass, no
   `GONE` line and no `NEW` line.
3. `git grep -n "midigenesis/arrange/" -- src/analysis include/midigenesis/analysis` prints nothing.
