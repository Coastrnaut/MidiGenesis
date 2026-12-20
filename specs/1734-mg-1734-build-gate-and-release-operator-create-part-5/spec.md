# Feature Specification: Packaged studio and CLI start smoke (MG-1734)

**Feature Branch**: `feat/g-build-acnames`
**Created**: 2026-12-20
**Status**: Draft
**Input**: ledger MG-1734 (CAP-0270 part 5, packaged studio (startup); actor operator; artifact build, gate and
release). AC-5: "The packaged studio and CLI start from the zip without the Qt build tools: cli --version exits 0 and
the studio opens offscreen with no loader error. Test `backlog.cap_0270.ac05_packaged_start_smoke` [fail: A loader
error on start.]" AC-8 is merged into AC-5 (no separate acceptance).

## Background

The real packaged start is already checked on main:

- the package check (`cmake/check_package.cmake` with the launch option) starts every program of the package's launch
  plan from the package itself, with the search path limited to the package's program folder and the system folders and
  the Qt build-tool variables removed; the gate's `zip-check` step runs it on the Windows release zip;
- the Linux CI job starts the packaged CLI with `--version` and the packaged studio with `--smoke-window`;
- the macOS bundle smoke (`tests/macos/bundle_smoke.cmake`) starts the bundle the same way.

What is missing is the test the acceptance names. The product test run builds no real package, so the named test must
prove the acceptance on a planted package: that the packaged start check covers the CLI `--version` and the studio's
non-interactive window start, that it starts them with no Qt build tools reachable, and that a loader error on start
fails it.

## Clarifications

### Session 2026-12-20 (autonomous defaults, recorded as reversible agent decisions)

- Q: Does the named test build and launch a real package? → A: no. The product run has no package; the test uses a
  planted synthetic package with the existing stand-in program in place of each shipped program. The real start stays
  in the gate's zip-check step and the Linux and macOS CI jobs (FR-006).
- Q: What does "opens offscreen" mean for the planted check? → A: the studio is started with its non-interactive
  window start (`--smoke-test`, which shows the main window and exits 0) and with no Qt platform variable set from
  outside; the plan must include the studio (the GUI is not skipped). Showing a real window stays with the real-package
  checks (FR-001, FR-006).
- Q: What counts as a loader error? → A: the start exits with the Windows "DLL not found" status 0xC0000135
  (3221225781). The planted case makes the studio stand-in exit with that status ; the check must fail and name the studio start and its exit code (FR-004).
- Q: Does the named test run on Linux and macOS too? → A: no, Windows only, like the existing package install check
  (`governance.r6_install_without_python`): the launch plan is the Windows zip's `.exe` programs, and Linux and macOS
  prove their packaged start in their CI jobs. It is listed in the Windows-only test registry with its reason, so off
  Windows it is reported Not Run (Disabled) (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The packaged start check covers the CLI and the studio (Priority: P1)

A release operator relies on the package check to prove that the zip's CLI and studio start on a machine without the
Qt build tools. The named test shows that the check's launch plan includes both starts with the right expected results.

**Why this priority**: without the CLI `--version` and studio window starts in the plan, a broken package passes.

**Independent Test**: list the launch plan of a planted complete package with the GUI included.

**Acceptance Scenarios**:

1. **Given** a planted complete package, **When** its launch plan is listed with the GUI included, **Then** it contains
   `midigenesis.exe --version` expecting exit 0 and `midigenesis_studio.exe --smoke-test` expecting exit 0.
2. **Given** the same package, **When** the plan is listed with the GUI skipped, **Then** the studio start is absent
   (the GUI rule is visible).

### User Story 2 - The start from the zip passes with no Qt build tools reachable (Priority: P1)

**Independent Test**: zip the planted package, run the package check with the launch option on the zip, and read the
start log of the stand-in.

**Acceptance Scenarios**:

1. **Given** the planted package as a zip, and Qt variables (for example a plugin path) set in the caller's environment,
   **When** the package check runs with the launch option, **Then** it exits 0, and the start log shows
   `midigenesis --version` and `midigenesis_studio --smoke-test` each started once with a search path of exactly the
   package's program folder plus the two system folders and no Qt platform or plugin variable.
2. **Given** the same run, **When** the package report is read, **Then** it records the launches with exit code 0 for
   both starts and says the GUI launch was not skipped.

### User Story 3 - A loader error on start fails the check (Priority: P1)

**Independent Test**: make the studio stand-in exit with the loader-error status and run the zip check again.

**Acceptance Scenarios**:

1. **Given** the studio stand-in exits with 0xC0000135, **When** the package check runs on the zip, **Then** it exits 1
   and prints a FAIL line naming `midigenesis_studio.exe --smoke-test` and the exit code.
2. **Given** the CLI stand-in fails `--version`, **When** the check runs, **Then** it exits 1 and names
   `midigenesis.exe --version`.

### Edge Cases

- The extracted zip folder and every temporary file are removed by the check; the test writes only under its own work
  folder in the build tree.
- Off Windows the test is not run (Windows-only registry); Linux and macOS prove their packaged start in CI.
- The stand-in opens no window, file (other than its start log) or socket; no real Qt program starts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST list the launch plan of a planted complete package with the GUI included and find
  `0<TAB>midigenesis.exe<TAB>--version` and `0<TAB>midigenesis_studio.exe<TAB>--smoke-test`, and MUST find the studio
  line absent when the GUI is skipped.
- **FR-002**: The test MUST zip the planted package (one top-level folder) and run the package check with the launch
  option on the zip, with the GUI included; the run MUST exit 0.
- **FR-003**: The test MUST read the stand-in's start log and prove that the CLI `--version` and the studio
  `--smoke-test` each started once, each with a search path of exactly three entries, the first being the package's
  program folder, while the caller's environment had Qt variables (`QT_PLUGIN_PATH`, `QT_QPA_PLATFORM`) and
  `CMAKE_PREFIX_PATH` set.
- **FR-004**: The test MUST plant a loader error (studio stand-in exit 0xC0000135) and prove that the check exits 1 and
  prints a FAIL line naming `midigenesis_studio.exe --smoke-test` with the exit code; and plant a failing CLI
  `--version` and prove the check names it.
- **FR-005**: The test MUST be CTest `backlog.cap_0270.ac05_packaged_start_smoke`, pass on the line
  `packaged start smoke: OK` printed only after every check passed (any problem ends the run with a non-zero exit, so
  the pass line adds nothing to the exit code), have a reviewed test-honesty entry for its script, run offline with no live model or provider call, and be listed in the gate core step's
  dropped list (it is registered in the Qt-free build too and runs in test-release), and be listed in the Windows-only
  test registry with its reason.
- **FR-006**: The feature MUST NOT change what the shipped programs, the package check or the gate do; the real
  package start stays in the gate's zip-check step and the platform CI jobs. The only change outside tests is an
  optional exit code for the existing test stand-in program.

### Key Entities

- **Planted package**: the synthetic file list of the existing package-check fixture, written under the test's work
  folder, with the stand-in copied over each program in the launch plan.
- **Launch plan**: the lines `<expected exit><TAB><program>[<TAB><argument>...]` the package check prints.
- **Start log**: one line per stand-in start, `<program><TAB><arguments><TAB><search path>`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The named test passes on a clean build and fails if the CLI `--version` or the studio window start is
  removed from the launch plan (2 of 2 starts covered).
- **SC-002**: A planted loader error on the studio start and a planted CLI failure are each reported (2 of 2 planted
  failures caught), with exit 1 from the check.
- **SC-003**: The test finishes in under 2 minutes and makes zero network connections.

## Assumptions

- The planted package reuses `tests/repo_check/r6-281/package-files.txt` and the install-time attribution step, as the
  existing package-check test does.
- The existing stand-in program (`mg_package_standin`) is reused; an optional variable naming its failure exit code
  is added without changing its default behaviour, so `governance.r6_install_without_python` is unchanged.
- AC-8 needs no separate test (merged into AC-5 by the ledger).
