# Contract: the four CTests

| CTest | Command | Pass condition | Planted failing cases |
|---|---|---|---|
| governance.r7_test_oracle_allowlist | cmake -DROOT -DWORK -P tests/governance/r7/test_oracle_allowlist.cmake | PASS_REGULAR_EXPRESSION `r7_test_oracle_allowlist: OK` | subject header included; unlisted library linked; subject header through a local helper; missing lists |
| governance.r7_tests_no_holdout_names | cmake -DROOT -DWORK -P tests/governance/r7/tests_no_holdout_names.cmake | `r7_tests_no_holdout_names: OK` | holdout folder name; backup folder name |
| governance.r7_harness_mutation_driver | cmake -DROOT -DWORK -P tests/governance/r7/harness_mutation_driver_test.cmake | `r7_harness_mutation_driver: OK` | new passes while old fails; map row missing; unknown new id; changed property; missing name |
| core.r7_harness_helpers | mg_core_tests r7_harness_selftest <path of mg_core_tests> | `r7_harness_helpers: OK` | a planted failed check whose report must not print OK (run in a child, asserted) |

All: LABELS governance (core.r7_harness_helpers: LABELS core), TIMEOUT 120, no RUN_SERIAL (each uses its own WORK).
Each script prints OK only after its self-test detected every planting and the real scan found no violation.

Implemented details (T023): governance.r7_test_oracle_allowlist runs six plantings (subject_header, unlisted_link,
helper_indirect, missing_lists, product_symbol, unlisted_include) and prints `r7_test_oracle_allowlist: OK tests=<n>
plantings=6`; angle-bracket includes pass as system headers unless their name starts with `midigenesis/`, `Q`, `sqlite`
or `fluidsynth`, or the file exists under include/, src/, tests/ or third_party/ (those must be on ALLOW_INCLUDES).
The planted registrations of governance.r7_tests_no_holdout_names are written into WORK at run time (no committed
fixture names the folder).
