# Feature Specification: MG-2777 macOS seam bodies, SQLite special names and POSIX song locations (test names over work on main)

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2777-mg-2777-extends-mg-986-platform-seam-for-process-environment-and-err`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2777 (extends MG-986 platform seam; source R8-504): AC-1/AC-4 macOS bodies for the platform seam (host_statistics, task_info, sysctl, flock); AC-2/AC-5 noFollowOpenText (or the seam) returns :memory: unchanged; AC-3/AC-6 quickstart accepts an absolute POSIX path off Windows. Tests backlog.r8_504.ac01..ac06 [fail: planted: MG-986 behaviour reverted]."

## What is already on main (per AC)

The ledger lists three asks twice (AC-4 repeats AC-1, AC-5 repeats AC-2, AC-6 repeats AC-3). All three are implemented
on main; this feature adds no behaviour, only the ledger's six test names over the existing checks.

- **AC-1 / AC-4, macOS seam bodies: met.** `src/platform/host_info_macos.cpp` (MAC-RUN-007, commit 4d8e87de8) measures
  host CPU load with `host_statistics`, process memory with `task_info`, the CPU name with `sysctl` and other process
  names with `proc_listpids`/`proc_pidpath`; `NamedProcessLock` uses `flock` on every POSIX host
  (`src/platform/platform_posix.cpp` lines 200-270). Test: `core.r7_platform_seam`
  (`tests/core_standalone/r7_platform_seam_check.cpp`), which on macOS requires the source `task_info`.
- **AC-2 / AC-5, SQLite special names unchanged: met.** `src/platform/nofollow_macos.cpp` line 20 returns `:memory:`,
  the empty name and `file:` names unchanged (commit 1e32b4ca6); Windows and Linux use the pass-through seam. Test:
  `core.r7_platform_seam` (the special-name loop, every platform) and `test_workspace_durability` memoryTargetRefused.
- **AC-3 / AC-6, POSIX song location: met.** `src/composer/quickstart.cpp` lines 146-161 (`checkLocation`, MAC-RUN-013,
  commit 12bd090b5) accept a parent that starts with exactly one `/` off Windows and join with `/` (a parent with `.` or `..` parts is refused everywhere, and `//` stays a network share); Windows keeps its
  drive and share rules byte for byte. Test: `core.composer_quickstart`
  (`tests/core_standalone/composer_quickstart_check.cpp` lines 137-149).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Should each test run only the part of the check that proves its AC, or the whole existing check? → A: The whole existing check. Corrected at the analyze step: the seam check accepts "not available" measurements on any host, so a revert of the macOS bodies would pass; the check program gets one guard (hosts with bodies, Windows, Linux and macOS, must measure, and macOS must name a CPU). No product file changes.
- Q: Does AC-3 also cover the MCP host-config path rule (MAC-RUN-009)? → A: No. AC-3 names the quick start only; the host-config rule is a separate item and is not touched here.
- Q: Is a POSIX folder path on Windows to be accepted too? → A: No. Windows keeps its drive and share rules; the test on Windows checks that a POSIX path is still refused there.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ledger's tests name the work that already exists (Priority: P1)

A reviewer runs the ledger's six test names and gets the existing checks of the three behaviours, on the platform that
has each behaviour, so the feature can be recorded without new scope.

**Why this priority**: the whole feature.

**Independent Test**: each of `backlog.r8_504.ac01`..`ac06` runs and passes on main; with the behaviour of its AC
reverted on the platform that has it, its test fails.

**Acceptance Scenarios**:

1. **Given** main, **When** the six tests run on Windows, Linux and macOS CI, **Then** each passes.
2. **Given** the macOS host bodies reverted to the unavailable stand-ins, **When** `ac01`/`ac04` run on macOS, **Then** they fail (the check requires the `task_info` source).
3. **Given** the special-name early return removed, **When** `ac02`/`ac05` run on macOS, **Then** they fail (a special name comes back changed).
4. **Given** the POSIX branch of the location check removed, **When** `ac03`/`ac06` run on Linux or macOS, **Then** they fail (`/Volumes/Music` is refused).

### Edge Cases

- On Windows, the host of runs of record, `ac01`/`ac04` check the Windows bodies and `ac02`/`ac05` the pass-through
  seam, so a macOS-only revert is caught only by macOS CI; `ac03`/`ac06` check that Windows still refuses a POSIX
  path. This is stated in the test comments, not hidden.
- AC-2 names `noFollowOpenText`; the fix lives in the seam it calls (`noFollowOpenPath`), which the ledger allows ("or seam").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The six ledger test names MUST exist and run the existing checks: `ac01`, `ac02`, `ac04`, `ac05` the platform seam check; `ac03`, `ac06` the quick-start check.
- **FR-002**: No product behaviour, output or file changes; Windows outputs stay byte-identical. The only code change is the guard in the seam check program (Clarifications Q1).
- **FR-003**: Each test MUST state in its registration comment which platform proves its AC.
- **FR-004**: Tests that run the same check MUST NOT run at the same time as each other, because the check uses a fixed lock name and folder.

### Key Entities

- None (test names only).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All six tests pass on main on Windows, and on Linux and macOS CI.
- **SC-002**: Each planted revert of scenarios 2-4 makes its two tests fail on the platform named; the reverts are run once by hand on a scratch branch on that platform (never committed) and their results are named in the merge note.

## Assumptions

- No CHART input, metric or registry row is involved.
- Stored projects and songs are not read or changed.
- The duplicate ACs are kept as separate test names because the ledger names six tests.

## Notes

- No split; under 1 h.
