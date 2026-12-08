# Contract: registration of the converted tests (MG-981)

In `tests/r6/experiments.cmake` (inside the existing Python3_FOUND block), per entry NN in 10, 60, 14, 15, 26:

```cmake
mg_r7_converted_test(NAME research.r6_eNN
    PROGRAM r6_eNN RUNNER mg_core_tests SOURCES r6/eNN/test_eNN.cpp
    SUBJECT_HEADERS none SUBJECT_LIBS none            # the subject is reached only as a subprocess
    ALLOW_INCLUDES tests/harness/*.h tests/harness/recorded/*.h
    ALLOW_LINKS mg_test_harness
    FIXTURES r6/eNN/fixtures
    OLD_HARNESS tests/r6/eNN/test_eNN.py
    SUBPROCESS_SCRIPTS r6/eNN/residual_eNN.py scripts/experiments/run_experiment.py)
set(_mg_eNN_args --evidence "$<TARGET_FILE:mg_evidence>" --python "${Python3_EXECUTABLE}" --src "${CMAKE_SOURCE_DIR}")
if(TARGET midigenesis_ws)
    list(APPEND _mg_eNN_args --dev-bin "$<TARGET_FILE_DIR:midigenesis_ws>")   # dry-run part only
endif()
add_test(NAME research.r6_eNN COMMAND <mg_core_tests runner invocation of r6_eNN> ${_mg_eNN_args})
set_tests_properties(research.r6_eNN PROPERTIES LABELS research PASS_REGULAR_EXPRESSION "r6_eNN: OK"
                     FAIL_REGULAR_EXPRESSION "FAIL " TIMEOUT <e10 900, e60 600, e14 300, e15 3600, e26 1800> [PROCESSORS 2 for e15])
```

- Each of the five entries has its own add_test block today; names, labels, timeouts and E15's PROCESSORS 2 stay as
  listed in the spec (FR-010). E26 passes no `--dev-bin` (its runner run needs no studio binary); E10's `--dev-bin` is
  added only `if(TARGET midigenesis_ws AND TARGET midigenesis)`.
- Without `--dev-bin` the program prints the old skip line word for word (`skip: ...`), and the honesty reason stays as
  registered in `tests/r6/end_user_paths/honesty-reasons.json`.
- The real-shaped fixtures' regeneration rows go to `tests/r6/r7/recorded-fixtures.json`; `governance.r7_fixture_regeneration`
  is registered by MG-975 inside `if(TARGET midigenesis_ws)`, so no new Qt-dependent CTest is added here.
- Program output: one `FAIL <id>: <message>` line per failed check, the residual step's output passed through, then
  `r6_eNN: OK checks=<n>` only when nothing failed; exit 0 or 1.
