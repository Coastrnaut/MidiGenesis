# Feature Specification: MG-1142 DAW report checks report not_run without evidence

**Feature Branch**: `feat/mg-1136-1142-kit-daw`

**Created**: 2026-12-11

**Status**: Draft

**Input**: User description: "governance.daw_reaper_reports and governance.daw_ableton_reports report not_run without evidence: today the check prints OK and exits 0 when the evidence folder is missing (and Ableton prints OK when every Live run is pending); both must print NOT RUN and exit 77; the repository-check driver passes 77 through; the repository-check registration gains a skip return code; planted tests. Acceptance file: research b81 section 3 (D1-D5)."

## Clarifications

### Session 2026-12-11

- Q: Is a single pending Live run directory checked alone (as the self-test and `--write` do) a skip or a pass? → A: A skip (NOT RUN, exit 77); nothing was compared (FR-003).
- Q: Does a root with one pending and one compared Live run skip? → A: No; one compared run is enough for OK or FAILED.
- Q: What does the driver do on a CMake older than 3.29, which cannot exit 77 from a script? → A: It fails with a message naming exit 77 (never a pass); local and CI CMake are 3.29 or newer.
- Q: Should D5 (CTest shows Not Run) run on machines where the evidence exists? → A: No; that sub-check runs only when the evidence folder is absent and reports which branch it took.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A missing evidence folder is a visible skip, never a pass (Priority: P1)

A reviewer reads a gate or CI result. When the local DAW import evidence (`.autonomy/evidence/MG-104` for REAPER,
`.autonomy/evidence/MG-295` for Ableton Live) is not present on that machine, the two DAW report tests show as
"Not Run" with a reason, so nobody cites them as evidence that the DAW imports agree.

**Why this priority**: a test that passes with no evidence is a false claim in every gate summary (crosswalk T24).

**Independent Test**: on a checkout without the evidence folders, `ctest -R governance.daw_reaper_reports` and
`-R governance.daw_ableton_reports` report Not Run; the check prints `NOT RUN` and exits 77.

**Acceptance Scenarios**:

1. **Given** the REAPER run root does not exist, **When** `daw-reaper-reports` runs, **Then** it prints
   `daw_reaper_reports: NOT RUN (local evidence not available: <arg>; not in git)`, exits 77 and prints no OK line (D1).
2. **Given** the Ableton run root does not exist, **When** `daw-ableton-reports` runs, **Then** it prints
   `daw_ableton_reports: NOT RUN (local evidence not available: <arg>; not in git)`, exits 77, no OK line.
3. **Given** an Ableton run root whose every run is pending (no Live reports), **When** the check runs, **Then** it
   prints `daw_ableton_reports: NOT RUN (no Live run has reports: <arg>)`, exits 77, no OK line; a single pending run
   directory checked alone gives the same NOT RUN line and exit 77.
4. **Given** either check exits 77 under CTest, **When** the test runs, **Then** CTest shows it as Not Run (skipped),
   never Passed (D3, D5).

---

### User Story 2 - Real evidence keeps today's verdicts (Priority: P1)

With evidence present the checks compare reports exactly as today: agreement passes with the OK line; disagreements,
missing reports, an input hash mismatch, a stale comparison record, no run directories or a newest REAPER run below
SMF export version 2 fail (exit 1).

**Why this priority**: the change must not weaken any failing path (b81 3.1 items 2-4).

**Independent Test**: the existing planted self-tests of both checks pass with unchanged results, apart from the two
pending cases that now expect NOT RUN (D4).

**Acceptance Scenarios**:

1. **Given** a planted agreeing REAPER or Live run, **When** the root is checked, **Then** OK and exit 0.
2. **Given** an existing root with no run directories, **When** the check runs, **Then** exit 1 (unchanged).
3. **Given** a root with one pending Live run and one compared, agreeing run, **When** checked, **Then** OK and exit 0
   (a pending run beside a compared run is not a skip).

---

### User Story 3 - The skip reaches CTest through the shared registration (Priority: P1)

A test author registers a repository check that may legitimately skip. The registration accepts a skip return code,
the driver passes that exit code through instead of turning it into a failure, and a governance check proves both DAW
registrations carry it (D2, D3).

**Independent Test**: `governance.r8_repo_check_skip` passes: a planted check exiting 77 is Not Run through the driver,
exit 1 fails, exit 0 passes; both DAW registrations have skip code 77 and their pass expression; a planted
registration without the skip code is rejected.

**Acceptance Scenarios**:

1. **Given** a registration with skip code 77, **When** the check exits 77, **Then** the driver exits 77 and CTest
   reports Not Run.
2. **Given** a check exiting 1 or another non-zero code, **When** the driver runs, **Then** the test fails as today.
3. **Given** a planted registration listing lacking `SKIP_RETURN_CODE 77`, **When** the registration check reads it,
   **Then** it is rejected with a message naming the test.

### Edge Cases

- A CMake older than 3.29 cannot exit with a chosen code from script mode: the driver then fails the test with a
  message naming exit 77 (a failure, never a pass).
- The test-stamp wrapper (MG-1199) passes the exit code through unchanged.
- A missing REAPER root is a skip even when `--write` is given (nothing to write).
- The registration name and subcommand do not change, so the repository-check batch parity stays consistent (b81 3.1
  item 7).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `daw-reaper-reports` MUST print `daw_reaper_reports: NOT RUN (local evidence not available: <arg>; not in
  git)` and exit 77 when its run root does not exist, and MUST NOT print `daw_reaper_reports: OK` then.
- **FR-002**: `daw-ableton-reports` MUST do the same with its own prefix when its run root does not exist.
- **FR-003**: `daw-ableton-reports` MUST print `daw_ableton_reports: NOT RUN (no Live run has reports: <arg>)` and exit
  77 when every run it checks is pending (no Live reports) and no run failed; a single pending run directory gives the
  same result.
- **FR-004**: OK (exit 0) MUST be printed only after at least one run was compared and none had an unexplained
  disagreement; every existing failing path MUST keep exit 1.
- **FR-005**: The repository-check driver MUST exit with 77 when the check exits 77 (on CMake 3.29 or newer) and MUST
  keep failing for any other non-zero exit.
- **FR-006**: The repository-check registration MUST accept an optional skip return code that sets the CTest skip
  property; both DAW registrations MUST use 77 and keep their pass expression.
- **FR-007**: A governance test `governance.r8_repo_check_skip` MUST prove FR-005 and FR-006 with planted cases (exit
  77 Not Run, exit 1 fails, exit 0 passes; registrations carry 77; a planted registration without it is rejected) and,
  when the evidence folders are absent on the machine, that CTest reports both DAW tests as Not Run (D5).
- **FR-008**: The planted self-tests of both checks MUST cover the NOT RUN paths (missing root for both, all-pending
  Ableton root and single pending run) and keep every other self-test result (D4); they run in
  `governance.r6_repo_check_helpers`.

### Key Entities

- **Run root**: the evidence folder a DAW check reads (REAPER: `reaper-*` runs; Ableton: `ableton-*` runs).
- **Skip (Not Run)**: a test outcome meaning "no evidence on this machine"; never counted as a pass.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a machine without the evidence folders, 2 of 2 DAW report tests show Not Run and 0 show Passed.
- **SC-002**: 100% of the existing failing self-test cases still fail, and the agreeing cases still pass.
- **SC-003**: The governance test rejects 1 of 1 planted registration lacking the skip code.

## Assumptions

- Gate summaries and the ledger evidence already count a CTest "Not Run" as not passed; no change to them is needed
  here (b81 3.1 item 6 is met by CTest's own skip status).
- A pending single Ableton run checked with `--write` is a skip too (nothing compared, nothing written).
