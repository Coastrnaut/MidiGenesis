# Feature Specification: The package check refuses test-only libraries

**Feature Branch**: `feat/g005-runner` (ledger id MG-2096)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-2096 AC-3: The package check fails when the Qt test framework DLL (Qt6Test.dll) or another
test-only library is found in the studio package. Test backlog.cap_0490b.ac01_refuse_test_dll_in_package [fail: A package
containing Qt6Test.dll passes the check.]"

## Background

The release package check (`mg_repo_check check-package`, driven by `cmake/check_package.cmake`, MG-123/MG-856) refuses
missing programs, excluded Qt components, model and debug files and developer paths. It has no rule for test-only
libraries: a deployment step that copies the Qt test framework (Qt6Test.dll), used only by the test programs, into the
studio package would pass, and the package would ship a library no user program needs and whose notices were never
reviewed for distribution.

## Clarifications

### Session 2026-12-19

Autonomous defaults (reversible decisions; nobody was asked).

- Q: Which libraries are "test-only"? → A: By file name, case-insensitive, anywhere in the package: the Qt test frameworks
  (`Qt6Test*.dll`, `Qt5Test*.dll`, `Qt6QuickTest*.dll`, `Qt5QuickTest*.dll`, and the Linux `libQt6Test.so*`,
  `libQt5Test.so*`), GoogleTest and GoogleMock (`gtest*.dll`, `gmock*.dll`), Catch2 (`Catch2*.dll`) and the Boost test
  framework (`boost_unit_test_framework*.dll`, `boost_prg_exec_monitor*.dll`).
- Q: What does the check report? → A: One problem line per file, `test-only library shipped: <relative path>`, and exit 1,
  like the other package rules.
- Q: Does this change the package itself? → A: No; the current install rules already ship none of these, so a real package
  still passes. Only planted packages are used in the tests.
- Q: How is the acceptance test run? → A: As the check's own planted self-test (`mg_repo_check check-package --self-test`),
  which builds each planted package in a scratch folder and expects its exit code and lines; the acceptance CTest name
  runs that self-test, so the rule is proven by the same program a release uses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A package with the Qt test framework fails (Priority: P1)

A release engineer checks a studio package into which Qt6Test.dll was copied by mistake. The check fails and names the file.

**Why this priority**: it is the acceptance criterion.

**Independent Test**: CTest `backlog.cap_0490b.ac01_refuse_test_dll_in_package`.

**Acceptance Scenarios**:

1. **Given** a planted complete package (which passes the check), **When** `bin/Qt6Test.dll` is added, **Then** the check
   exits 1 and prints `test-only library shipped: bin/Qt6Test.dll`.
2. **Given** a planted complete package, **When** another test-only library (`bin/gtest.dll`, or `bin/qt6testd.dll` in lower
   case) is added, **Then** the check fails the same way for that file.
3. **Given** the planted complete package with no test library, **When** it is checked, **Then** it passes (`problems: 0`).

### Edge Cases

- A library whose name only contains "test" but is not a test framework (for example `latest.dll`, `Qt6Network.dll`):
  not refused.
- A test-only library under a plugin folder (`plugins/x/Qt6Test.dll`): refused (the whole package is scanned).
- Several test-only libraries: one problem line each.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `check-package` MUST report `test-only library shipped: <path>` for every packaged file whose name matches a
  test-only pattern listed in Clarifications (case-insensitive), and fail (exit 1).
- **FR-002**: The rule MUST apply to a package folder and to a ZIP package (the driver extracts the ZIP and runs the same
  static check).
- **FR-003**: The check's planted self-test MUST include a passing complete package and planted Qt6Test.dll, lower-case
  Qt test debug library and GoogleTest packages that fail with the line above.
- **FR-004**: Files not matching the patterns are unaffected; the package report (manifest) is unchanged for a package
  without test-only libraries.

### Key Entities

- **Test-only library**: a packaged file whose name matches a test framework pattern.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted packages with a test-only library fail, each naming its file.
- **SC-002**: The planted complete package and a package with a look-alike name (`latest.dll`) pass (2 of 2).

## Assumptions

- The pattern list is closed and lives with the other package rules; adding a framework is a reviewed change.
- The studio package is the one product package; the rule runs on every package the check reads.
