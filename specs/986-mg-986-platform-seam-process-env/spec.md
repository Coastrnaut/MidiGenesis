# Feature Specification: Platform seam for process, environment and error mode, and the campaign on it

**Feature Branch**: `feat/mg-986-988-linux-seams` (group L2; spec directory `specs/986-mg-986-platform-seam-process-env`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-986 (Round 7 group L2): Platform seam for process, environment and error mode, and src/evolution/campaign.cpp on it. Adds include/midigenesis/core/platform.h with Windows and POSIX implementations (process start, environment, error mode, executable suffix) instead of scattered _WIN32, and moves src/evolution/campaign.cpp onto it. Determinism criteria (lead decision 2026-12-06): -ffp-contract=off, no -ffast-math, no -march=native; Windows dev outputs byte-identical; Linux uses dev fixtures only; run of record stays on Windows. Acceptance: campaign outputs on Windows byte-identical on dev fixtures (pinned hashes); no _WIN32 left in src/evolution; Qt-free link check passes; ctest -R \"^(core\.r7_platform_seam|core\.r7_campaign_identity)$\" passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, section "L2 — Linux platform seams (core and tools)". Predecessor MG-869 (pass).

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default (CLAUDE.md "work autonomously").

- Q: Which source of process CPU time should the POSIX implementation use? → A: The process resource usage (user and system time separated, source string `getrusage`); the former POSIX `std::clock` fallback is replaced. Windows keeps `GetProcessTimes` unchanged.
- Q: How does the seam start a program on Windows? → A: Through the wide C runtime pipe with an outer quote pair around the whole command (as mg_ledger's runProgram does today), with UTF-8/WTF-8 arguments converted to UTF-16; no Win32 process API, no shell other than the platform shell the C runtime uses.
- Q: Where do the identity pins come from? → A: From the unchanged build of this branch's base commit (main edd176914), recorded in the test source before any campaign code changes; the pins are SHA-256 hex strings.
- Q: Is the CPU-time and UTC part of the seam in scope although the plan names only process start, environment, error mode and executable suffix? → A: Yes; they are the only operating-system calls of src/evolution/campaign.cpp, so FR-004 needs them in the seam.
- Q: What does the seam do when a program start or quoting is not possible? → A: Return exit code -1 with empty output; never throw and never fall back to another mechanism.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One place for every operating-system difference (Priority: P1)

A maintainer porting MidiGenesis to Linux x64 (the second platform added by the owner on 2026-12-06) needs the
operating-system differences used by the Qt-free core and the tools to live behind one small, documented seam instead
of `_WIN32` branches scattered through the sources. The seam answers: start a program and read its output, read and
set environment variables, suppress the system error dialogs, the executable file suffix, the text line end, whether
file names compare case-insensitively, the UTC calendar time and the process CPU times.

**Why this priority**: every later Linux feature (MG-987, MG-988, MG-989..MG-993) builds on this seam; without it each
port invents its own branch.

**Independent Test**: `core.r7_platform_seam` exercises every seam function on the host platform and checks the
documented per-platform answers (suffix `.exe` on Windows and empty on POSIX; line end CRLF on Windows and LF on POSIX;
an environment variable set through the seam is read back unchanged, including non-ASCII UTF-8; a started child's
standard output and exit code are returned; an argument that cannot be quoted safely is refused).

**Acceptance Scenarios**:

1. **Given** a Windows Release build, **When** `core.r7_platform_seam` runs, **Then** it prints
   `r7_platform_seam_check: OK` and every per-platform answer matches the Windows column of the seam contract.
2. **Given** a POSIX build of the same commit (no patches), **When** the same test runs, **Then** it passes with the
   POSIX column of the contract.
3. **Given** an argument containing a NUL, CR or LF byte (or, on Windows, `"` or `%`), **When** a program start is
   requested with it, **Then** the seam refuses (exit code -1, nothing started).

---

### User Story 2 - The overnight campaign runs on the seam and its Windows outputs do not change (Priority: P1)

The owner's campaign runner (MG-129, `src/evolution/campaign.cpp`) is the only file of `src/evolution` with
operating-system branches (UTC time and process CPU time). It moves onto the seam. The campaign outputs that are
deterministic on the dev fixture (`tests/fixtures/campaign_small.json`) must stay byte-identical on Windows.

**Why this priority**: the plan's rule is that platform seams leave Windows outputs byte-identical; the campaign is the
seam's first user in mg_core.

**Independent Test**: `core.r7_campaign_identity` runs the dev fixture campaign and compares the SHA-256 of
`campaign.json`, of each job's `best.mid` and of the timing-free projection of each job's `result.json` and of
`checkpoint.json` with hashes pinned from the build before the change.

**Acceptance Scenarios**:

1. **Given** the dev fixture campaign, **When** `core.r7_campaign_identity` runs on Windows after the change, **Then**
   every pinned hash matches (the hashes were produced by the unchanged main build).
2. **Given** the campaign report, **When** it is written on Windows, **Then** `cpuTimeSource` is still
   `GetProcessTimes` and the report schema and field set are unchanged.
3. **Given** the sources of `src/evolution`, **When** they are searched for `_WIN32`, **Then** there is no match.

---

### User Story 3 - The core stays Qt-free and network-free (Priority: P2)

The seam is linked by mg_core and, later, by the tools that link no mg_core (mg_ledger, mg_job_run). It must not pull
Qt or a network library into mg_core.

**Independent Test**: the configure-time Qt-free link check (`mg_assert_qt_free(mg_core)`) and
`governance.qt_free_core` pass.

**Acceptance Scenarios**:

1. **Given** a configure of the main tree, **When** the Qt-free guard walks the mg_core link closure, **Then** it
   reports no Qt or network item.

### Edge Cases

- An environment variable that is not set is reported as absent (not as an empty string); a set-but-empty variable is
  reported as empty on POSIX, while on Windows the C runtime stores an empty value as unset (contract table).
- A child program that cannot be started returns exit code -1 (POSIX: a shell that reports 127 is passed through as
  the child's exit code, as before).
- Process CPU time unavailable: the source string names the failure and the times are 0 (Windows: the existing
  `GetProcessTimes failed`).
- POSIX has no separate kernel time from `std::clock`; the seam uses the process resource usage, which separates user
  and system time, and names its source `getrusage`. Windows strings are unchanged.
- Non-ASCII UTF-8 (including a lone surrogate encoded as WTF-8, as mg_ledger passes today) in a program argument or an
  environment value reaches the child unchanged on Windows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST provide the public header `include/midigenesis/core/platform.h` declaring the seam:
  program start with captured standard output (and optional standard input text and standard error capture), shell
  argument quoting, environment read/set/unset in UTF-8, error-dialog suppression, executable suffix, text line end,
  case-insensitive file-name flag, UTC calendar time and process CPU times.
- **FR-002**: The seam MUST have exactly one Windows implementation file and one POSIX implementation file, selected by
  the build system; the header is the only place that tests the platform macro.
- **FR-003**: The seam MUST be a Qt-free, network-free library that mg_core links and that tools linking no mg_core can
  link on its own.
- **FR-004**: `src/evolution/campaign.cpp` MUST use the seam for UTC time and process CPU times; `src/evolution` MUST
  contain no `_WIN32`.
- **FR-005**: On Windows every seam answer used by existing code MUST equal the previous inline behaviour
  (`GetProcessTimes` with the same rounding, `gmtime_s`, `SetErrorMode` flags
  `SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX`, the C runtime pipe with the same quoting
  rules as mg_ledger's process.cpp).
- **FR-006**: CTest `core.r7_platform_seam` MUST check every seam function on the host (see User Story 1).
- **FR-007**: CTest `core.r7_campaign_identity` MUST pin the hashes named in User Story 2 from the unchanged build and
  fail on any difference, printing the differing file.
- **FR-008**: The seam MUST NOT add an outbound network connection, a download or a new environment dependency; build
  flags stay within the determinism criteria (`-ffp-contract=off` for GCC/Clang, no `-ffast-math`, no
  `-march=native`).
- **FR-009**: A failed program start or an unquotable argument MUST return exit code -1 with empty output, without throwing and without a fallback mechanism.
- **FR-010**: The seam MUST NOT log or print environment values or command lines; callers decide what to report.

### Key Entities

- **Seam contract**: the per-platform table of answers (Windows column, POSIX column) recorded in
  `contracts/platform-seam.md`.
- **Identity pins**: the SHA-256 values of the dev fixture campaign outputs, kept in the test source.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 occurrences of `_WIN32` in `src/evolution` (was 3).
- **SC-002**: 100% of the pinned campaign hashes (campaign.json, 4 best.mid, 4 result projections, 1 checkpoint
  projection) match on Windows after the change.
- **SC-003**: `ctest -R "^(core\.r7_platform_seam|core\.r7_campaign_identity)$"` passes on the Windows Release build,
  and the full Release suite has no new failure.
- **SC-004**: The Qt-free guard and `governance.qt_free_core` pass.
- **SC-005**: The seam library and `core.r7_platform_seam` compile from the same commit on Linux with GCC (when a Linux
  toolchain is available on the host; otherwise recorded as not run, never as a pass).

## Assumptions

- The dev fixture is `tests/fixtures/campaign_small.json` (4 jobs, population 4, 2 generations); jobs are deterministic
  by design (MG-129), so their exported MIDI and scores are stable across runs on one platform.
- Timing fields (`wallSeconds`, CPU seconds, `startedUtc`) are not deterministic and are excluded from the pinned
  projections.
- Linux uses dev fixtures only; the run of record stays on Windows. Linux presets come from MG-983 (other group); a
  Linux compile of the Qt-free targets may be done by hand with a separate build directory.
- Moving the tools (mg_ledger, mg_job_run, mg_repo_check) and the CMake scripts onto the seam is MG-987 and MG-988.
