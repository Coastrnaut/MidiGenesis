# Research: MG-1199

## R1 Which subjects ran in this invocation

- **Decision**: read `<build>/Testing/Temporary/LastTest.log`. CTest recreates it when an invocation starts and appends
  each test's block ("N/M Testing: <name>", output, "Test Passed." / "Test Failed.") as the test finishes, so a test
  that starts after the subjects (DEPENDS) sees all of them. A subject absent from the log is re-run by the old path.
- **Rationale**: no wrapper around subject commands, no change to their output; a missing or unreadable log only means
  "re-run everything" (today's cost, never a vacuous pass).
- **Alternatives**: a marker file written by each subject (needs a command wrapper, changes 17 registrations); the folder
  modification time (cannot tell "ran and touched nothing" from "did not run"); CTestCostData.txt (written only at the
  end of the invocation).
- **To confirm in implement (T002)**: the log path when the gate runs `ctest --preset` with `--output-junit`, and the
  block format at `-j 24`; recorded in evidence/.

## R2 Ordering without pulling

- **Decision**: DEPENDS on every subject, not FIXTURES_CLEANUP.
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
