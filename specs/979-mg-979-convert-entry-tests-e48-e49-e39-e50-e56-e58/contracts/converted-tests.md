# Contract: converted tests of MG-979

Common registration exactly as MG-976 contracts/converted-tests.md (`mg_r7_converted_test()`, RUNNER `mg_core_tests`,
ALLOW_LINKS `mg_test_harness`, ALLOW_INCLUDES tests/harness headers, no subject headers or libraries, arguments
`--evidence --python --src --work`, LABELS research, PASS_REGULAR_EXPRESSION `r6_eNN: OK`, added FAIL_REGULAR_EXPRESSION
`FAIL [A-Za-z0-9_.-]+:`, inside `if(Python3_FOUND AND TARGET mg_evidence)`).

| CTest | Subject (6.4) | Timeout | Old sites (main) | Planted cases | Residual | Guard |
|---|---|---|---|---|---|---|
| research.r6_e48 | `entry step --entry E48 --step stage1`, `entry analyze --entry E48` | 600 | 23 | 9 | residual_e48.py | none |
| research.r6_e48_dry_run (new) | `run_experiment.py E48` dry run (LIMIT override) | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e49 | `entry analyze --entry E49` | 600 | 33 | 15 + n=300 | - | none |
| research.r6_e49_dry_run (new) | `run_experiment.py E49` dry run (TARGET override) | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e39 | `entry analyze --entry E39 --root DIR`, runner block (T4, no binary) | 1800 | 25 | 6 + 4 | - | none |
| research.r6_e50 | `entry analyze --entry E50 --stage seed, reachable, full --code C` | 1800 | 30 | 10 + 3 | - | none |
| research.r6_e50_dry_run (new) | `run_experiment.py E50` dry run (MAX_CODES override) | 1800 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e56 | `entry analyze --entry E56 --stage plan, full` | 900 | 27 | 6 + 1 | - | none |
| research.r6_e56_dry_run (new) | `run_experiment.py E56` dry run | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e58 | `entry analyze --entry E58 --stage plan, full` | 600 | 25 | 6 + 1 | - | none |
| research.r6_e58_dry_run (new) | `run_experiment.py E58` dry run (one-seed list) | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |

Check blocks per program as MG-976: 1 fixture manifest (E49 also capture seeds off the registered list), 2 baseline,
3 planted cases and ruling plants, 4 O10 refusals and call log, 5 condition 10 (one missing-required-key case giving exit
5 and one missing-optional-key case giving the old result per entry), 6 condition 5, 7 residual subprocess (E48), 8
registration-freeze pin, 9 runner block (E39 only). The sum of sites over the converted program, the dry-run program and
the residual file is never below the old count.
