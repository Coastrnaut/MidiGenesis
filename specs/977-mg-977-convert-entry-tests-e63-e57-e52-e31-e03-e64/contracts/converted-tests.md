# Contract: converted tests of MG-977

Common registration exactly as MG-976 contracts/converted-tests.md (`mg_r7_converted_test()`, RUNNER `mg_core_tests`,
ALLOW_LINKS `mg_test_harness`, ALLOW_INCLUDES tests/harness headers, no subject headers or libraries, arguments
`--evidence --python --src --work`, LABELS research, PASS_REGULAR_EXPRESSION `r6_eNN: OK`, added FAIL_REGULAR_EXPRESSION
`FAIL [A-Za-z0-9_.-]+:`, inside `if(Python3_FOUND AND TARGET mg_evidence)`).

| CTest | Subject (6.4) | Timeout | Other properties | Old sites (main) | Planted cases | Residual | Guard |
|---|---|---|---|---|---|---|---|
| research.r6_e63 | `entry analyze --entry E63` | 900 | - | 29 | 8 | - | none |
| research.r6_e63_dry_run (new) | `run_experiment.py E63` dry run (stand-in holdout) | 900 | - | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e57 | `entry step --entry E57 --step random-plans`, `entry analyze --entry E57` | 900 | - | 26 | 4 | - | none |
| research.r6_e57_dry_run (new) | `run_experiment.py E57` dry run | 900 | - | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e52 | `entry step --entry E52 --step passages`, `entry analyze --entry E52` | 600 | - | 38 | 8 | residual_e52.py | none |
| research.r6_e52_dry_run (new) | `run_experiment.py E52` dry run, three phases | 900 | - | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e31 | `entry step --entry E31 --step briefs`, `entry analyze --entry E31` | 900 | - | 36 | 6 | - | none |
| research.r6_e31_dry_run (new) | `run_experiment.py E31` dry run | 900 | - | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e03 | `entry analyze --entry E03` | 1200 | PROCESSORS 2 | 41 | 8 | - | none |
| research.r6_e03_dry_run (new) | `run_experiment.py E03` dry run | 1200 | PROCESSORS 2 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e64 | `entry step --entry E64 --step perturbations, writer`, `entry analyze --entry E64` | 300 | - | 34 | 8 | - | none |
| research.r6_e64_dry_run (new) | `run_experiment.py E64` dry run | 900 | - | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |

Check blocks per program as MG-976: 1 fixture manifest, 2 baseline, 3 planted cases, 4 O10 refusals and call log,
5 condition 10 (one missing-required-key case giving exit 5 and one missing-optional-key case giving the old
result per entry), 6 condition 5, 7 residual subprocess (E52 only), 8 registration-freeze pin. The sum of sites over the
converted program, the dry-run program and the residual file is never below the old count.
