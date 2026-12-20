# Feature Specification: Build job limits in the CMake presets (MG-1742)

**Feature Branch**: `feat/g-build-acnames`
**Created**: 2026-12-20
**Status**: Draft
**Input**: ledger MG-1742 (CAP-0272 part 2, build job limits (CMake); actor operator; artifact build, gate and release).
AC-2: "Build job limits are set at the CMake preset level, so builds follow them without hand-typed start lines. Test
`backlog.cap_0272.ac02_job_limit_in_presets` [fail: The limit is set only in a wrapper script.]"

## Background

The agent presets already carry the limit: the build presets `agent-release` and `agent-ninja-release` set 8 parallel
jobs, and the test presets `agent-release` and `agent-ninja-release` set 8 parallel test jobs, which the agent product
and tier test presets inherit. Nothing checks it, so a preset edit could drop the limit and leave it only in hand-typed
start lines or wrapper scripts. This feature adds the test the acceptance names.

## Clarifications

### Session 2026-12-20 (autonomous defaults, recorded as reversible agent decisions)

- Q: Which presets count as "agent" presets? → A: every build and test preset whose name starts with `agent-`
  (today: build `agent-release`, `agent-ninja-release`; test `agent-release`, `agent-ninja-release`,
  `agent-ninja-product`, `agent-ninja-tier-fast/gate/extended/release`). A new `agent-` preset is covered automatically
  (FR-001, FR-002).
- Q: What is the required limit? → A: exactly 8, the owner's agent limit (2026-12-03, `-j 8`); a different value is a
  failure that names the preset and the value found (FR-003).
- Q: Are the gate's and CI's presets in scope? → A: no. The gate passes its own test job count (`-j 24`, owner
  2026-12-07) and CI uses its own presets; only the agent presets carry the 8-job limit (Assumptions).
- Q: Does the test run on Linux and macOS too? → A: yes. It only reads the presets file (no build, no Windows
  facility), so it runs on every host and is not in the Windows-only registry (FR-005).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Agent builds follow the limit from the preset (Priority: P1)

An operator or agent runs `cmake --build --preset agent-ninja-release` or `ctest --preset agent-ninja-release` and gets
at most 8 parallel jobs with no `-j` typed.

**Independent Test**: read the presets file and resolve each agent preset's job count.

**Acceptance Scenarios**:

1. **Given** the repository's presets file, **When** the test runs, **Then** each `agent-` build preset sets 8 jobs and
   each `agent-` test preset resolves, directly or through the presets it inherits, to 8 test jobs, and the test passes.
2. **Given** at least one agent build preset and one agent test preset, **When** none exists, **Then** the test fails
   (nothing to check is not a pass).

### User Story 2 - A dropped limit is caught (Priority: P1)

**Acceptance Scenarios**:

1. **Given** a copy of the presets with the job count removed from one agent build preset, **When** the check runs on
   it, **Then** it reports that preset as having no limit.
2. **Given** a copy with an agent test preset's job count changed to 16, **When** the check runs, **Then** it reports
   the preset and the value 16.

### Edge Cases

- A test preset that inherits from a preset that inherits again: the job count is taken from the nearest preset in the
  chain that sets it.
- An inherited name that does not exist in the file is a failure, not a silent skip.
- A presets file with an `include` field (presets pulled in from other files) is reported as unsupported, a failure,
  rather than checked partly; the file has none today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The test MUST read `CMakePresets.json` and check every build preset whose name starts with `agent-` for a
  job count of 8.
- **FR-002**: The test MUST check every test preset whose name starts with `agent-` for an execution job count of 8,
  taken from the preset itself or the nearest preset in its inherits chain that sets one.
- **FR-003**: A missing count, a different value, a missing inherited preset, an `include` field, or no agent build or
  test preset at all
  MUST each be a failure naming the preset (and the value found).
- **FR-004**: The test MUST run the same check on two planted copies of the presets (limit removed from one agent
  build preset; an agent test preset's limit set to 16) and require each to be refused.
- **FR-005**: The test MUST be CTest `backlog.cap_0272.ac02_job_limit_in_presets`, print `job limits in presets: OK` only
  when every check passed, end with a non-zero exit on any failure, have a reviewed test-honesty entry, run offline on every host
  (not Windows-only) and be listed in the gate core step's dropped list.
- **FR-006**: No preset, wrapper or product file changes.

### Key Entities

- **Agent preset**: a build or test preset whose name starts with `agent-`.
- **Resolved job count**: the `jobs` field of a build preset; the `execution.jobs` field of a test preset or of the
  nearest preset in its inherits chain.

## Success Criteria *(mandatory)*

- **SC-001**: All agent presets (2 build, 7 test today) are checked and pass on the repository file.
- **SC-002**: Both planted defects are refused (2 of 2).
- **SC-003**: The test runs in under 10 seconds and needs no build.

## Assumptions

- The gate and CI presets keep their own job counts; they are outside this acceptance.
- Wrapper scripts may still pass `-j 8`; the acceptance requires the preset to hold the limit, not that wrappers omit it.
