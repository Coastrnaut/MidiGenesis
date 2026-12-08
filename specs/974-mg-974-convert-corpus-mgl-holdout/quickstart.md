# Quickstart: MG-974

Prerequisites: MG-966 on the branch; MG-913 on main for the G6 wave; MG-947 on main for the e13 wave. Builds and ctest
only through the build token (CLAUDE.md slot rules).

1. `git merge main`; snapshot main's properties:
   `cmake -DMODE=props-snapshot -DBUILD_DIR=<build> -DREGEX="^(governance\.r6_corpus_.*|governance\.r6_critique_stored_corpus|governance\.r6_mgl_mine_diagnostics.*|governance\.r6_holdout_(unsealed|after_freeze)|research\.r6_e13.*)$" -DOUT=specs/974-mg-974-convert-corpus-mgl-holdout/evidence/properties-main.txt -P tests/harness/mutation_driver.cmake`
2. Per family: write the program, its map (`evidence/<stem>.assertion-map.md`), its case file; run `-DMODE=run` while the
   old harness still exists; `-DMODE=map-lint`.
3. Swap the registration COMMAND, add `mg_r7_converted_test(...)`; snapshot the branch; `-DMODE=props-compare`.
4. One commit: replacement + evidence + deleted old harness + honesty-reasons.json + no_python_tooling.cpp edits.
5. Validate: `ctest --preset agent-ninja-release -R "^(governance\.r6_corpus_census|governance\.r6_corpus_loader|governance\.r6_critique_stored_corpus|governance\.r6_mgl_.*|governance\.r6_holdout_unsealed|governance\.r6_holdout_after_freeze|research\.r6_e13|research\.r6_e13_loader_parity|governance\.r7_test_oracle_allowlist|governance\.r7_tests_no_holdout_names|governance\.r6_test_honesty)$"`.
   Expected: all pass (census and critique may skip with the old line where local evidence is absent).
6. Never name, open, list or hash the sealed holdout folder or its backup; prune it before any search under out/.
