# Research: MG-1142

## R1 Exit pass-through from a CMake script
- Decision: `cmake_language(EXIT 77)` (CMake 3.29+), the precedent of tests/cmake/musicxml_xsd_test.cmake and
  tests/cmake/mg_test_stamp_run.cmake. Older CMake: FATAL_ERROR naming exit 77 (a failure, never a pass).
- Alternatives: WILL_FAIL or a pass regex on NOT RUN - rejected, both report Passed.

## R2 Proving "CTest shows Not Run" without the evidence state of the machine
- Decision: the governance script writes a hand-made CTestTestfile.cmake (add_test + SKIP_RETURN_CODE 77) whose tests
  run the real driver and the real mg_repo_check on planted roots (missing root -> 77, empty root -> 1, an agreeing
  planted reaper run is not needed: `self-test` gives 0), then runs `ctest --test-dir` on it and reads the summary.
  No configure step, so it is fast and generator-free.
- D5 (the real registrations) runs only when `.autonomy/evidence/MG-104` / `MG-295` are absent, with the branch taken
  printed.

## R3 Reading registration properties
- Decision: `ctest --show-only=json-v1` of the build, parsed with `string(JSON)`; the checker function is run on the
  real listing and on a planted listing without SKIP_RETURN_CODE (must reject).

## R4 Ableton "every run pending"
- Decision: liveRun reports pending to its caller; the root mode skips when no run was compared and none failed; a
  single run directory skips when pending.
