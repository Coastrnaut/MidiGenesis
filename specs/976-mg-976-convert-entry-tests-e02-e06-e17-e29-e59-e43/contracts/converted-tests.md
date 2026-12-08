# Contract: converted tests of MG-976

Common to every row: registered with `mg_r7_converted_test(NAME ... PROGRAM test_eNN RUNNER mg_core_tests SOURCES
tests/r6/eNN/test_eNN.cpp SUBJECT_HEADERS none SUBJECT_LIBS none ALLOW_INCLUDES tests/harness/*.h ALLOW_LINKS
mg_test_harness FIXTURES tests/r6/eNN/fixtures OLD_HARNESS tests/r6/eNN/test_eNN.py SUBPROCESS_SCRIPTS
tests/r6/eNN/residual_eNN.py)`; the caller keeps `add_test` and `set_tests_properties`. Arguments: `--evidence
$<TARGET_FILE:mg_evidence> --python ${Python3_EXECUTABLE} --src ${CMAKE_SOURCE_DIR} --work <test work dir>`. Properties
kept from main: LABELS research, PASS_REGULAR_EXPRESSION `r6_eNN: OK`, TIMEOUT as below, no RUN_SERIAL, no PROCESSORS;
added FAIL_REGULAR_EXPRESSION `FAIL [A-Za-z0-9_.-]+:`. Registration stays inside the existing `if(Python3_FOUND)` block
and adds `AND TARGET mg_evidence`.

| CTest | Subject (named per 6.4) | Timeout | Old sites (main) | Planted cases | Residual file | Guard |
|---|---|---|---|---|---|---|
| research.r6_e02 | `mg_evidence entry analyze --entry E02` | 900 | 36 | 17 | residual_e02.py (brief_order) | none |
| research.r6_e02_dry_run (new) | `run_experiment.py E02` dry run | 900 | dry-run subset of the 36 | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e06 | `entry step --entry E06 --step plan, propose, row`, `entry analyze --entry E06` | 900 | 32 | 9 | residual_e06.py only for sites listed with a reason (annex) | none |
| research.r6_e06_dry_run (new) | `run_experiment.py E06` dry run | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws AND TARGET midigenesis_ws_mcp)` |
| research.r6_e17 | `entry step --entry E17 --step record`, `entry analyze --entry E17` | 600 | 73 | 31 | residual_e17.py | none |
| research.r6_e29 | `entry analyze --entry E29` | 600 | 39 | 11 | residual_e29.py | none |
| research.r6_e29_dry_run (kept name) | `run_experiment.py E29` dry run | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e59 | `entry analyze --entry E59` | 300 | 35 | 8 | residual_e59.py | none |
| research.r6_e59_dry_run (new) | `run_experiment.py E59` dry run | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |
| research.r6_e43 | `entry analyze --entry E43` | 900 | 29 | 12 | residual_e43.py | none |
| research.r6_e43_dry_run (new) | `run_experiment.py E43` dry run | 900 | dry-run subset | - | - | `if(TARGET midigenesis_ws)` |

The dry-run assertions are counted inside the old file's map (one map per old file); each row names which program holds
it. The sum over the converted program, the dry-run program and the residual file is never below the old count.

## Per test, the fixed check blocks (in this order)
1. Fixture manifest: every listed sha256 matches; no unlisted file in fixtures/.
2. Baseline: real-shaped run folder -> result fields asserted against hand-written constants.
3. Planted cases of the old test, one block each, same names as in the old file.
4. O10: five refusals (exit 7, code, attempt line, no result.json) plus extra and reordered call.
5. Condition 10: one missing-required-key fixture per required key group (exit 5 naming key and file); one
   missing-optional-key fixture per optional key (old default result).
6. Condition 5: one planted raise case (record per spec annex).
7. Residual subprocess (`residual_eNN: OK` required).
8. Registration freeze: sha256 of `scripts/experiments/frozen.json` equals the value pinned in the test (a change fails the
   test and points at FR-014).
