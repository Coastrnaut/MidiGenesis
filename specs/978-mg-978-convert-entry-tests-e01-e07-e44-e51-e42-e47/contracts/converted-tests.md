# Contract: converted tests of MG-978

Common registration exactly as MG-976 contracts/converted-tests.md (`mg_r7_converted_test()`, RUNNER `mg_core_tests`,
ALLOW_LINKS `mg_test_harness`, ALLOW_INCLUDES tests/harness headers, no subject headers or libraries, arguments
`--evidence --python --src --work`, LABELS research, PASS_REGULAR_EXPRESSION `r6_eNN: OK`, added FAIL_REGULAR_EXPRESSION
`FAIL [A-Za-z0-9_.-]+:`, inside `if(Python3_FOUND AND TARGET mg_evidence)`).

| CTest | Subject (6.4) | Timeout | Old sites (main) | Planted cases | Residual | Guard |
|---|---|---|---|---|---|---|
| research.r6_e01 | `entry analyze --entry E01` | 600 | 29 | 10 | - | none |
| research.r6_e01_dry_run (new) | `run_experiment.py E01` dry run | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e07 | `entry analyze --entry E07` | 600 | 34 | 9 | - | none |
| research.r6_e07_dry_run (new) | `run_experiment.py E07` dry run | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e44 | `entry analyze --entry E44` | 600 | 42 | 9 + 3 C29 | residual_e44.py | none |
| research.r6_e44_dry_run (new) | `run_experiment.py E44` dry run (3 dev songs) | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e51 | `entry analyze --entry E51` | 600 | 27 | 6 + 2 kappa | - | none (also in `_mg_temp_leak_tests`) |
| research.r6_e51_dry_run (new) | `run_experiment.py E51` dry run | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e42 | `entry step --entry E42 --step pair-fields`, `entry analyze --entry E42`, `equiv` (class I) | 900 | 24 | 5 + 1 registered-mode | - | none |
| research.r6_e42_dry_run (new) | `run_experiment.py E42` dry run (mock, 24 briefs) | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e47 | `entry analyze --entry E47` | 600 | 26 + 5 | 9 | residual_e47.py | none |
| research.r6_e47_dry_run (new) | `run_experiment.py E47` dry run | 600 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |

Check blocks per program as MG-976: 1 fixture manifest (E42 also the class P old-commit pins), 2 baseline, 3 planted cases
and ruling plants, 4 O10 refusals and call log, 5 condition 10 (one missing-required-key case giving exit 5 and one
missing-optional-key case giving the old result per entry), 6 condition 5, 7 residual subprocess (E44, E47), 8
registration-freeze pin. The sum of sites over the converted program, the dry-run program and the residual file is never
below the old count.
