# Feature Specification: Portable tests (core, cli, research, governance, repo_check and ledger)

**Feature Branch**: `feat/mg-992-993-linux-ci` (Round 7 group L4, spec directory `specs/992-mg-992-portable-tests-part-1`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-992: Portable tests for core, cli, research (tests/r6), governance, repo_check and ledger (tests/ledger_cpp) tests. Path, executable-suffix and process fixes in those test areas; Windows-only tests carry a `windows_only` CTest label and are skipped on Linux with a named reason. Acceptance: the Windows test count and results are unchanged; on Linux every test runs or is skipped with a named reason; `ctest --preset windows-msvc-release -R "^(governance\.r7_windows_only_labels)$"` passes. Dev fixtures only on Linux; the run of record stays on Windows. This host has no Linux compiler, so Linux behaviour is first exercised by the Linux CI job of MG-993."

## Clarifications

### Session 2026-12-07

Autonomous run (CLAUDE.md: no blocking questions); each answer is the recommended option, a reversible lead decision.

- Q: How should a Windows-only test be skipped on Linux: CTest "Disabled" with a reason property, or a replacement command that exits with a skip code? → A: CTest "Disabled" plus the `MG_SKIP_REASON` property, applied after registration by the one registry, because it needs no change to any existing add_test call and never runs a Windows-only command on Linux.
- Q: Should the existing non-Windows branches of Windows-only test scripts that print a pass line be changed? → A: Yes, only the non-Windows branch: it prints `SKIPPED (windows_only): <reason>` and no pass line, so a direct run off Windows can never report a pass; the Windows branch stays byte-identical.
- Q: On which platforms does `governance.r7_windows_only_labels` run? → A: On every platform; it applies the Windows rules (no `windows_only` test disabled, no stale registry name) on Windows and the non-Windows rules (every `windows_only` test disabled) elsewhere.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A Linux test run never fakes a pass for a Windows-only test (Priority: P1)

A maintainer runs the Release test suite on Linux (the MG-993 CI job, dev fixtures only). Tests that can only
exercise Windows behaviour (Windows data protection, the Windows job-object runner, the Windows process
start-failure status) are reported as not run, each with a named reason, instead of printing a pass line on a path
that checked nothing or failing for a reason unrelated to the product.

**Why this priority**: a skipped check reported as a pass is the honesty defect the project's test-honesty rules
forbid; it would make the first Linux CI result misleading.

**Independent Test**: list the configured suite on a non-Windows configuration (or the simulated listing the
governance check builds) and confirm every test labelled `windows_only` is marked not-run with a non-empty reason.

**Acceptance Scenarios**:

1. **Given** a Linux configuration of the suite, **When** the test list is produced, **Then** every test in the
   Windows-only registry carries the `windows_only` label, a non-empty skip reason and is disabled (reported "Not Run
   (Disabled)" by CTest, never "Passed").
2. **Given** a Linux run, **When** the maintainer wants to know why a test did not run, **Then** the reason is shown
   by the test listing (`ctest --show-only=json-v1`, property `MG_SKIP_REASON`) and by the Linux CI job's skip report
   step (MG-993).

---

### User Story 2 - Windows results stay exactly as they were (Priority: P1)

A maintainer runs the same suite on Windows. Every test that ran before still runs, with the same command, pass
condition, timeout and outcome; the only change is that Windows-only tests also carry the `windows_only` label and a
reason property.

**Why this priority**: Windows is the platform of record; the run of record and every gate run there.

**Independent Test**: compare the Windows Release test count before and after the change and run the full Release
suite; the governance check refuses a Windows listing in which any `windows_only` test is disabled.

**Acceptance Scenarios**:

1. **Given** the Windows Release configuration, **When** the suite is listed, **Then** the test count is the count
   before this feature plus the new governance test(s) of this feature, and no test is disabled by the registry.
2. **Given** a planted Windows listing in which a `windows_only` test is disabled, **When** the governance check
   runs, **Then** it fails and names the test.

---

### User Story 3 - The label and reason rules are enforced (Priority: P2)

A later feature adds a Windows-only test. The governance check `governance.r7_windows_only_labels` makes sure the
label, the reason and the platform behaviour stay consistent, and that the registry names only tests that exist.

**Why this priority**: keeps the Linux report honest as tests are added during Round 7.

**Independent Test**: run the check on the configured listing (pass) and on planted listings (each refused with a
named defect).

**Acceptance Scenarios**:

1. **Given** a planted listing with a `windows_only` test without a reason, **When** the check runs, **Then** it
   fails naming the test.
2. **Given** a planted listing with a reason but no `windows_only` label, **When** the check runs, **Then** it fails.
3. **Given** a planted non-Windows listing in which a `windows_only` test is not disabled, **When** the check runs,
   **Then** it fails.
4. **Given** a registry entry naming a test that is not registered on Windows, **When** the check runs on the
   Windows listing, **Then** it fails as a stale entry.

### Edge Cases

- A test registered only when an optional tool is present (Python, a target such as `mg_job_run`): the registry
  marks it only when it exists; a name absent on the Windows listing is a stale entry (defect), a name absent on a
  non-Windows listing is allowed (the test may not be built there).
- A test whose script already has a non-Windows branch that prints a pass line: it is listed Windows-only so the
  fake pass can never be reported; its Windows path is unchanged.
- A test that fails on Linux for a reason that is a product portability defect: it is not hidden behind
  `windows_only`; it is reported by the first Linux CI run and fixed in a scoped follow-up (MG-994..MG-999 reserved for
  freeze-critical fixes, otherwise a new id).
- A result that depends on library behaviour on Linux is reported library_unspecified (not reproduced), never a pass.
- Tests that are registered only on Windows today (inside a Windows-only CMake branch) do not exist on Linux and
  keep their Windows registration unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST have one Windows-only registry (a single file under tests/) that lists every
  Windows-only test with one named reason per entry.
- **FR-002**: Every registered Windows-only test MUST carry the CTest label `windows_only` and the test property
  `MG_SKIP_REASON` with a non-empty reason of at least 10 characters, on every platform.
- **FR-003**: On a non-Windows configuration every registered Windows-only test MUST be disabled (reported as not
  run, never as passed).
- **FR-004**: On Windows no registered Windows-only test may be disabled, and the command, pass condition, timeout,
  serial flag and working directory of every existing test MUST stay unchanged.
- **FR-005**: The governance test `governance.r7_windows_only_labels` MUST check the configured listing: label and
  reason appear together, reasons are non-empty, Windows listings have no disabled `windows_only` test, non-Windows
  listings have every `windows_only` test disabled, and every registry name exists on the Windows listing.
- **FR-006**: The governance test MUST refuse at least four planted listings (missing reason, reason without label,
  Windows listing with a disabled entry, non-Windows listing with an enabled entry) and one planted stale registry
  name, naming the defect each time.
- **FR-007**: The first registry MUST cover the tests whose checks exist only on Windows in the core, cli, research,
  governance, repo_check and ledger areas, at least: Windows data protection (DPAPI) transcript tests, the Windows
  job-object runner test (`governance.job_run`) and the Windows process start-failure status test
  (`governance.r6_ledger_cpp_bind_start_failure`).
- **FR-008**: Path, executable-suffix and process assumptions found by inspection in the six test areas MUST be made
  portable only where the Windows behaviour stays byte-identical (for example a suffix taken from the platform
  instead of a literal `.exe` in a non-Windows branch); anything that cannot be fixed without a Linux toolchain is
  recorded for the Linux CI run rather than hidden.
- **FR-008a**: A non-Windows branch of a registered Windows-only test script MUST NOT print that test's pass line;
  it prints `SKIPPED (windows_only): <reason>` instead. The Windows branch stays byte-identical.
- **FR-009**: The check MUST be a repository check program subcommand (C++ tooling rule), started by a CMake
  driver, with no Python.
- **FR-010**: Nothing in this feature reads registered evaluation inputs, out/r6-holdout or its backup; Linux tests use
  dev fixtures only.

### Key Entities

- **Windows-only registry entry**: a test name and its reason.
- **Test listing**: the configured suite as produced by `ctest --show-only=json-v1` (name, labels, properties).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On Windows, the Release test count after the feature equals the count before plus the new governance
  test(s), and the full Release suite has no new failure.
- **SC-002**: `ctest --preset windows-msvc-release -R "^(governance\.r7_windows_only_labels)$"` passes and refuses 5
  of 5 planted cases.
- **SC-003**: On Linux (first measured by the MG-993 CI job), 100% of tests either run or are reported not run with
  a named reason; zero `windows_only` tests are reported as passed.
- **SC-004**: Zero existing Windows tests change command, pass condition or outcome.
- **SC-005**: `governance.r7_windows_only_labels` finishes in under 60 s on the development host (CTest timeout 300 s).

## Assumptions

- No Linux toolchain is available on the development host; Linux outcomes are unverified until the MG-993 CI job
  runs on main, and the lead confirms that run after merge.
- CTest's "Disabled" state is the skip mechanism on Linux (it is reported as not run, never counted as pass or
  fail); the reason travels as a test property visible in the test listing.
- Tests registered inside existing Windows-only CMake branches keep that registration (they are not created on
  Linux), so they need no registry entry.
- Product portability defects found by the first Linux CI run are fixed in scoped follow-ups, not by labelling.
- Platform seams and determinism criteria from round7-plan.md section 3 (c) apply unchanged.
