# MG-3937: requirement by requirement

Each row was judged by reading the code and the assertion. Whether the tests pass is in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md.

| Requirement | Code | Assertion read | Verdict |
|---|---|---|---|
| FR-001 | `src/cli/main.cpp:1883` ("shape.lock_violation"), `src/cli/main.cpp:2196` ("harmonize.lock_violation"), `src/cli/main.cpp:2273` ("restyle.lock_violation"): the shared check; the old comparison is gone | `cli.locks_before_saving_writers`: the check stands before the first write in all three | met |
| FR-002 | `src/cli/main.cpp:225` (int refuseLocked) takes the code | `tests/core_standalone/locks_before_saving_check.cpp:762` (void shapeCases), `tests/core_standalone/locks_before_saving_check.cpp:828` (void harmonizeAndRestyleCases): code, text and exit code | met |
| FR-003 | the shared check asks the old comparison first (read in `checkLocksBeforeSaving`) | the five earlier codes are each expected in `shapeCases` and `harmonizeAndRestyleCases` | met |
| FR-004 | same | the accepted cases of both functions: each result passes the shared check | met |
| FR-005 | without a lock the check returns at once | old and new program compared (C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md) | met |
| FR-006 | none, it is about the tests | both functions run in `cli.locks_before_saving_commands` | met |
| SC-001 | as FR-001 | `shapeCases`: tempo, pedal and expression, no file | met |
| SC-002 | as FR-004 | `shapeCases`: earlier bars, another track, a lock on notes only | met |
| SC-003 | none | the earlier tests of the three commands are unchanged and pass (C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md) | met |
| SC-004 | none, it is about the tests | planted faults 3937a to 3937c in C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-3937-results.md | met |
| AC-1 | as FR-001 | `shapeCases` | met |
| AC-2 | as FR-004 | `shapeCases` | met |
| AC-3 | the two commands change no key and no controller themselves, so only a planted change can show it | planted faults 3937b and 3937c: refused with the check, written with the old comparison | met |
| AC-4 | as FR-002, FR-003, FR-005 | same tests | met |
| AC-5 | as FR-006 | same | met |
