# Feature Specification: Paid program split into mg_real_run

**Feature Branch**: `round8/mg-1078-1101-paidroute` (group G18; spec folder `specs/1081-mg-1081-paid-program-split`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1081 (Round 8, handle F39-D with F27-C, group G18, wave 4, start X06; branch only, never on the frozen
build). Master plan sections R8F39 and R8F27 ("split target/options and paid-run program from test binary with
F39/F46"). Predecessors: MG-1078 (authorization gate, dry run, spy), MG-1013 (tools/tests/research-tools option split;
the tier manifest refuses a test whose command has the argument `real_validation`). Files: a new `mg_real_run` target,
the registration in `tests/qt/CMakeLists.txt`; shared files S5 (root `CMakeLists.txt` options) and S6
(`tools/CMakeLists.txt`).

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Does `mg_qt_tests real_validation` keep a stub that points to the new program? → A: No stub; the runner's usual
  unknown-program refusal applies, and the current runbooks name `mg_real_run`.
- Q: Do the command sources move out of `tests/tools`? → A: Not in this feature; the library and the new executable
  stay defined beside each other in `tests/qt/CMakeLists.txt` (the library also serves the mock tests); a later move to
  `tools/` is a follow-up.
- Q: Is the paid program built by default? → A: Yes (`MIDIGENESIS_BUILD_REAL_RUN` ON, and only when tests are built,
  since its library depends on the test support code); builds that do not need it set it OFF.
- Q: How does the tier check recognise the paid program in a test command? → A: By the executable's base name
  `mg_real_run` (with or without `.exe`) in the resolved test command, which also covers `$<TARGET_FILE:mg_real_run>`,
  plus the existing `real_validation` argument rule.
- Q: Which documents count as current runbooks? → A: The operator contract and any run guide under
  `docs/lab/engineering/rounds/round6/operator/` that names the client, plus the freeze tool list and its comment in
  `scripts/experiments/evidence.py`; everything else is historical.

## User Scenarios & Testing *(mandatory)*

Today the paid-run client `real_validation` is a program inside the test runner `mg_qt_tests`
(`mg_qt_tests real_validation <command> ...`). Every build of the tests builds the paid client, the test runner binary
that CTest starts can also spend money, and the freeze tooling hashes the whole test runner to pin the paid client. The
users are the operators of paid runs, the build engineer and the reviewers who must be able to say "no test can reach
the paid program".

### User Story 1 - The paid program is its own executable (Priority: P1)

An operator runs paid and local-model runs with `mg_real_run <command> ...`, with the same commands, options and outputs
as `mg_qt_tests real_validation <command> ...` had. The test runner no longer contains the program.

**Why this priority**: R8F39-D: "the paid program is never a test".

**Independent Test**: build; `mg_qt_tests real_validation spend-total` is refused as an unknown program; `mg_real_run
spend-total --key-ring-ledger <temp mock ledger>` prints the totals; the mock tests that drive the commands in process
still pass.

**Acceptance Scenarios**:

1. **Given** a build of this branch, **When** `mg_qt_tests` lists or starts its programs, **Then** `real_validation` is
   not among them (unknown program, non-zero exit).
2. **Given** `mg_real_run` with no arguments, **When** it starts, **Then** it prints the same usage line as before and
   exits 2.
3. **Given** the mock tests (`test_real_validation_connect`, `test_real_song_production` and the MG-1078..1080 tests),
   **When** they run, **Then** they pass unchanged, linking the command library directly.

---

### User Story 2 - No test can start the paid program (Priority: P1)

A test registration that starts `mg_real_run` (or passes `real_validation` as an argument) fails the configure-time
tier check, so a paid run can never become part of CTest.

**Why this priority**: closes the route by construction instead of by convention.

**Independent Test**: planted CMake projects with such a test; the tier check fails and names the test.

**Acceptance Scenarios**:

1. **Given** a planted test whose command is `mg_real_run spend-total`, **When** the tier check runs, **Then** it fails
   naming the test and "paid program".
2. **Given** a planted test whose command uses `$<TARGET_FILE:mg_real_run>`, **When** the tier check runs, **Then** it
   fails the same way.
3. **Given** the real test tree, **When** the tier check runs, **Then** it passes (no test starts the paid program).

---

### User Story 3 - The paid program can be left out of a build (Priority: P2)

A build that does not need paid runs (CI, core-only, release packaging) can turn the paid program off; the release
package never contains it.

**Why this priority**: R8F27-C option split; smaller builds and a smaller attack surface.

**Independent Test**: configure with the option off; the target does not exist and the tests still configure and
build.

**Acceptance Scenarios**:

1. **Given** `MIDIGENESIS_BUILD_REAL_RUN=OFF`, **When** the project configures, **Then** there is no `mg_real_run`
   target and the mock tests that need the command library still build (the library stays a test dependency).
2. **Given** an installed package (`cmake --install`), **When** it is produced, **Then** `mg_real_run` is not in it
   (the program has no install rule; the build folder that paid runs use as bin-root still holds it and its manifest
   lists it, so the freeze can hash it).

---

### User Story 4 - References follow the move (Priority: P2)

The evidence freeze tooling, the lab binary check and the current runbooks name `mg_real_run` as the paid client;
historical records keep their old commands.

**Why this priority**: the freeze record must hash the binary that actually spends money.

**Independent Test**: the freeze-tools test and the lab binary check pass naming `mg_real_run`; a text search of the
current (non-historical) runbooks finds no `mg_qt_tests real_validation`.

**Acceptance Scenarios**:

1. **Given** the freeze tool list, **When** the freeze config record is built, **Then** it hashes `mg_real_run` and no
   longer needs `mg_qt_tests` for the paid client.
2. **Given** a historical record (round 4/5 runbooks, P1 results, frozen evidence), **When** this feature lands,
   **Then** it is unchanged.

### Edge Cases

- The frozen bin-root and freeze worktree keep `mg_qt_tests real_validation`; nothing here touches them; runs on the
  frozen build keep their commands.
- A configure with tests on and the paid program off still builds the mock tests (the command library is built for
  them).
- Windows error-mode and crash handling of the old test main (`MG_TEST_MAIN_ARGS`) are kept by the new entry point.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new executable target `mg_real_run` MUST host the `real_validation` commands with the same command names,
  options, exit codes and outputs; its entry point MUST keep the error-mode and crash behaviour of the test main.
- **FR-002**: `mg_qt_tests` MUST NOT contain the `real_validation` program.
- **FR-003**: The command library (`mg_real_validation`) MUST remain available to the in-process mock tests.
- **FR-004**: A root option `MIDIGENESIS_BUILD_REAL_RUN` (default ON; effective only when tests are built) MUST control
  the `mg_real_run` target; OFF removes only the executable.
- **FR-005**: The tier check MUST refuse any test whose resolved command's executable base name is `mg_real_run`
  (with or without `.exe`, which covers the target-file form) or passes
  `real_validation`, naming the test and the reason "paid program".
- **FR-006**: `mg_real_run` MUST have no install rule, so no installed package contains it; the build-folder manifest
  (MG-1012, bin-root) lists it like every other built program.
- **FR-007**: The freeze tool list, the lab binary check and the current runbooks MUST name `mg_real_run` as the paid
  client; historical records MUST stay byte-identical.
- **FR-008**: Tests MUST be configure-time and mock only; none starts `mg_real_run` against a provider.
- **FR-009**: Apart from `mg_qt_tests` (which loses one program) and the new `mg_real_run`, no built program's
  sources, link inputs or outputs change (Windows byte identity of the other programs).

### Key Entities

- **Paid program (`mg_real_run`)**: the executable that can contact a provider and spend money.
- **Command library (`mg_real_validation`)**: the commands, linked by the paid program and the mock tests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 test runners contain the paid program (checked by listing every runner's programs).
- **SC-002**: 3 of 3 planted paid-program test registrations are refused by the tier check; the real tree passes.
- **SC-003**: with the option OFF the project configures and the mock tests build and pass.
- **SC-004**: `mg_real_run` usage and `spend-total` (mock ledger) outputs equal those of `mg_qt_tests real_validation`
  at the branch base (byte comparison of stdout and exit code).
- **SC-005**: 0 current runbook lines name `mg_qt_tests real_validation`; 0 historical records changed.

## Assumptions

- "Current runbooks" are the operator contract and run guides under `docs/lab/engineering/rounds/round6/operator/`
  that name the client; round 4/5 reports, P1 results, plans and Round 6/7 evidence records are historical and stay
  unchanged.
- The Python experiment pipeline's freeze tool list (`scripts/experiments/evidence.py`) is updated in place (one line
  and its comment); it is engineering-owned and stays the only Python touched.
- The MG-1012 manifest covers a whole build folder (the bin-root), not an installed package; it therefore lists
  `mg_real_run`, which the freeze must hash.

## Lead decisions 2026-12-10

- Historical records (recorded evidence, freeze records, earlier spec folders and run logs) and the frozen runbooks of
  the paid lane stay unchanged; only current references follow the move to `mg_real_run`. No FR/SC id changes.
