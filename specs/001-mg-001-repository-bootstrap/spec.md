# Feature Specification: MG-001 Repository bootstrap

**Feature Branch**: `main` (spec directory `001-mg-001-repository-bootstrap`; no per-feature branch)

**Created**: 2026-11-29

**Status**: Draft

**Input**: User description: "MG-001 Repository bootstrap: Create C++20 library, CLI, Qt Widgets executable and test targets with clear ownership. Define prioritized user stories, explicit non-goals, functional and negative requirements, success criteria and acceptance scenarios for: Clean x64 Debug and Release build with MSVC, CTest smoke and application startup. Respect locks, offline operation, existing architecture, and applicable IP constraints."

> Note: the toolchain named in the input (C++20, MSVC, Qt Widgets, CTest) is a product-level
> constraint fixed by the constitution, not a design choice made by this spec.

## Clarifications

### Session 2026-11-29

Autonomous run: answers below are documented reversible defaults chosen by the agent under the
owner's standing instruction, not owner approvals.

- Q: Which Windows compiler generation must the default build commands target? → A: Visual Studio 2026 (MSVC 19.5x) x64 is the default; Visual Studio 2022 support is deferred to MG-002 via an additional preset.
- Q: What is the minimum UI toolkit version the build accepts? → A: Qt 6.5 or newer, MSVC x64 build (verified host: 6.11.1).
- Q: How must the studio startup check run on machines without an interactive display? → A: Headless offscreen rendering with a 60-second timeout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Contributor builds the project from a fresh checkout (Priority: P1)

A contributor clones the repository onto a Windows x64 machine with the documented toolchain and
produces both a debug and an optimized build of every deliverable (composition library, command-line
tool, desktop studio, tests) with a small number of documented commands.

**Why this priority**: Nothing else in the 136-feature roadmap can be built or verified without a
reproducible build.

**Independent Test**: From a clean checkout, run the documented configure, debug build and release
build commands; all succeed with zero warnings treated as errors.

**Acceptance Scenarios**:

1. **Given** a clean checkout and the documented toolchain, **When** the contributor runs the
   documented configure and debug build commands, **Then** the library, command-line tool, desktop
   studio and all test programs are produced without errors.
2. **Given** the same checkout, **When** the release build command is run, **Then** the same set of
   deliverables is produced in optimized form.

---

### User Story 2 - Contributor verifies the build with automated smoke tests (Priority: P1)

After building, the contributor runs the documented test command and gets a pass/fail verdict that
covers the library, the command-line tool and the desktop studio's ability to start.

**Why this priority**: The constitution requires evidence-backed gates; a smoke suite is the first gate.

**Independent Test**: Run the documented test command for both debug and release; every registered
test passes and the run reports a non-zero count of tests.

**Acceptance Scenarios**:

1. **Given** a successful build, **When** the test command runs, **Then** library smoke tests, a
   command-line version check and a desktop studio startup check all pass.
2. **Given** a test registry with zero tests, **When** the test command runs, **Then** the run fails
   rather than reporting success.

---

### User Story 3 - Maintainer relies on clear module ownership (Priority: P2)

A maintainer can tell which deliverable owns which responsibility: the composition library has no
dependency on the desktop UI toolkit, the command-line tool depends only on the library, and the
desktop studio depends on the library plus UI services.

**Why this priority**: Clear boundaries keep the offline core usable without the UI and underpin MG-009.

**Independent Test**: Build a configuration with UI components disabled; the library, command-line
tool and library-only tests still build and pass.

**Acceptance Scenarios**:

1. **Given** UI components disabled, **When** the project is configured and built, **Then** the
   library, command-line tool and a library-only smoke test build and pass.

---

### User Story 4 - User starts the desktop studio (Priority: P3)

A user launches the desktop studio and sees a main window titled "MidiGenesis Studio".

**Why this priority**: Confirms the UI deliverable is runnable; features come later.

**Independent Test**: Launch the studio in automated smoke mode; it shows its window and exits with
success within 60 seconds.

**Acceptance Scenarios**:

1. **Given** a built studio, **When** it is started in smoke mode without a display, **Then** it
   starts, creates its main window and exits with code 0.

### Edge Cases

- The UI toolkit is not installed or not discoverable: configuration fails with an actionable message
  naming how to supply its location, or the contributor builds the UI-free configuration.
- A 32-bit compiler or an incompatible UI toolkit build is selected: configuration is refused.
- The command-line tool is invoked with no or unknown arguments: it prints usage and exits non-zero.
- Compiler warnings appear: the build fails (warnings are errors) so regressions cannot slip in.
- No network is available: configure, build and test still succeed (no downloads at build time).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST define four deliverable kinds: a composition library, a
  command-line tool, a desktop studio executable and test programs.
- **FR-002**: The composition library MUST NOT depend on the desktop UI toolkit, AI runtimes or audio
  devices.
- **FR-003**: The command-line tool MUST depend only on the composition library.
- **FR-004**: The project MUST build in debug and release configurations for Windows x64 from
  documented commands without manual file edits.
- **FR-005**: Compiler warnings at the project's warning level MUST fail the build.
- **FR-006**: The test runner MUST execute library smoke tests, a command-line version check, a
  command-line usage failure check and a desktop studio startup check.
- **FR-007**: The test run MUST fail if no tests are registered.
- **FR-008**: The command-line tool MUST print its version with `--version` and exit 0, and MUST exit
  non-zero with usage text for missing or unknown arguments.
- **FR-009**: The desktop studio MUST support a smoke mode that starts, shows the main window and exits 0.
- **FR-010**: The build MUST NOT download anything and MUST NOT commit personal absolute paths.
- **FR-011**: A UI-free configuration MUST build and test the library and command-line tool alone.
- **FR-012**: The existing MIT license and README MUST be preserved and installed with the binaries.
- **FR-013**: The default documented commands MUST target Visual Studio 2026 x64; the build MUST
  refuse a UI toolkit older than 6.5, a MinGW build of it, or a 32-bit compiler; other non-standard
  toolkit locations produce an ABI warning.
- **FR-014**: The studio startup check MUST run headless (offscreen) and fail if it exceeds 60 seconds.
- **FR-015**: Build outputs SHOULD be reproducible (deterministic compiler/linker mode enabled);
  bit-for-bit verification is deferred to MG-004.
- **FR-016**: The UI toolkit MUST be linked dynamically so its LGPL relinking terms can be met;
  full notice packaging is deferred to MG-123/MG-133.
- **FR-017**: The gate MUST be evidenced by captured configure/build/test logs with exit codes,
  stored with the source revision they tested.

### Key Entities

- **Composition library**: offline engine owning music data, MIDI and algorithms.
- **Command-line tool**: headless front end over the library.
- **Desktop studio**: interactive front end over the library and UI services.
- **Test programs**: automated checks registered with the test runner.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From a clean checkout, debug and release builds each complete with 0 errors and 0 warnings.
- **SC-002**: 100% of registered tests pass in both configurations, with at least 4 tests registered.
- **SC-003**: The desktop studio smoke start completes in under 60 seconds with exit code 0.
- **SC-004**: The UI-free configuration builds and passes its tests with 0 references to the UI toolkit.
- **SC-005**: A new contributor needs at most 5 documented commands to configure, build and test.

## Assumptions

- Contributors use Windows 11 x64 with the toolchain documented in the constitution; other platforms
  are out of scope (MG-132 covers portability research).
- The UI toolkit is installed by the contributor via its official installer; the build discovers it
  from standard locations or an explicit path, never a committed personal path.
- Non-goals: feature functionality beyond startup, packaging for clean machines (MG-123), CI (MG-008).
- No feature-branch-per-spec workflow: the repository works on `main` with scoped commits.
