# Quickstart: validate MG-1023

From the slot root, through the build and test tokens (see CLAUDE.md slot rules; -DMODE=try while a gate runs):

1. Build: `cmake --build --preset agent-ninja-release -j 8` (through `cmake/build_token.cmake`).
2. New tests: `ctest --preset agent-ninja-release -R "^core\.util_(errors|text|exit_table_agree|error_boundaries)$"
   -j 4 --timeout 900` -> 4/4 pass, each printing `errors_text_check: OK`.
3. Unchanged behaviour: `ctest ... -R "^core\.r6_(studio_exit_codes|exit_table_unified|studio_envelope)$|catalog|mgl"`
   -> all pass with no expectation edits.
4. Planted mismatch: the `exit_table_agree` case feeds two wrong tables (usage = 3; key `refused` on 8) and expects
   both to be reported (inside the test; no source edit needed).
5. Governance: `ctest ... -R "^(governance|docs)\."` -> only the four known round8/integ failures.
6. Compile-time agreement: changing any constant in ws_cli.h, param_parse.h, mgl/exit_codes.h, evidence cli.h or
   repo_check.h fails the build with a `static_assert` naming the table (manual spot check, then revert).
