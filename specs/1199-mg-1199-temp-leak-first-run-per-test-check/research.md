# Research: MG-1199

## R1 Which subjects ran in this invocation

- **Decision** (build engineer review, 2026-12-10): a "ran" stamp per subject, `<build>/temp-leak/<test>.ran`, written
  by the per-test temp helper's stamp runner (run id, start and end UTC time, exit code); a stamp older than the
  invocation marker written by the reset fixture counts as absent and the subject is re-run.
- **Rationale**: LastTest.log is buffered, shared by concurrent ctest runs on the same tree and written into by
  repeat-until-pass, so it cannot say reliably which tests ran in this invocation. A stamp is per test and per run.
- **Alternatives**: LastTest.log (withdrawn, reasons above); folder modification time (cannot tell "ran, touched nothing"
  from "did not run"); CTestCostData.txt (written only at the end).
- **Exit code**: the runner must pass the exact exit code (SKIP_RETURN_CODE, WILL_FAIL). `cmake_language(EXIT)` needs
  CMake 3.29; if the minimum CMake is lower on any CI host, the runner is a tiny C++ launcher in tests/support instead.
  T002 decides and records it.

## R2 Ordering without pulling

- **Decision**: DEPENDS on every subject, not FIXTURES_CLEANUP; DEPENDS only orders (review: "DEPENDS only orders the
  tests"), it never says whether a subject ran: that is the stamp's job.
- **Rationale**: CTest adds a fixture's cleanup test to any run that contains a test requiring the fixture. With
  FIXTURES_CLEANUP an agent's targeted run of one subject (for example `cli.r6_journeys` under `^cli\.`) would start the
  check, which would then re-run the 16 absent subjects (today's ~343 s). DEPENDS only orders tests that are both in the
  run.
- **Alternatives**: FIXTURES_CLEANUP (rejected above, although it was the gate-time plan's wording "fixture cleanup";
  the before/after check is kept: reset before, check after).

## R3 Empty roots before the run

- **Decision**: reuse MG-1034's `governance.r8_test_temp_reset` (FIXTURES_SETUP `mg_test_temp`), which empties every
  folder under `<build>/test-temp`.
- **Rationale**: same folder convention, already registered on the base; no second reset.

## R4 research.r6_e51

- **Decision**: separate check `governance.temp_leak_extended`, tier_extended, same script, one subject.
- **Rationale**: the default-tier check must not start an extended-tier test (review item 6); the extended runs (daily,
  before release, research checkpoints) keep the leak check.

## R5 Planted leaked child process

- **Decision**: the self-test starts a child that keeps `held.txt` open in its root, records the PID, runs the check,
  expects FAIL naming `held.txt`, then stops that PID only (the agents-kill-own-PIDs rule).
- **Rationale**: a leaked child shows up to the check as a leftover it still holds; this is what the old check also
  counted.
