# Contract: guard of every test program

- Report: with `MG_TEST_GUARD_REPORT=1` a guarded program prints exactly one line on standard output and ends with status 86 before `main()`
  (runners: before the chosen test program):
  `mg-test-start-guard/1 MG_NO_LIVE_CALLS=1 guard=on` or `mg-test-start-guard/1 MG_NO_LIVE_CALLS=0 guard=off`
- `0`, paid path named: `test runner: MG_NO_LIVE_CALLS=0: the guard is OFF; real models and stored keys can be reached`
- `0`, anything else: `test program: MG_NO_LIVE_CALLS=0 is followed only for mg_qt_tests provider_smoke --key-file FILE; the guard is ON`
- Other value V: `test program: MG_NO_LIVE_CALLS='V' is not 0 or 1; the guard is ON`
- `hybrid_run` with `0`: `hybrid_run: MG_NO_LIVE_CALLS=0: only the model server on this computer at port N can be reached`
- `core.test_program_guard` ends with `test_program_guard: OK test=N paid=1 product=N not-built=N`, or names each program:
  - `NAME: a test program without the guard`
  - `NAME: the guard is not on (VALUE): exit E, output 'O'`
  - `NAME: only mg_real_run may be a paid path outside the runners`
  - `NAME: a program of unknown origin; define test programs under tests/`
  - `NAME: a product program or tool carries the test guard`
  - `NAME: not built`
