# Feature Specification: tools/ledger and tools/job_run on the platform seam

**Feature Branch**: `feat/mg-986-988-linux-seams` (group L2; spec directory `specs/987-mg-987-ledger-and-job-run-portable`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-987 (Round 7 group L2): Moves tools/ledger (process, text, bind, reports, validate) and tools/job_run onto the seam. Determinism criteria (lead decision 2026-12-06): -ffp-contract=off, no -ffast-math, no -march=native; Windows dev outputs byte-identical; Linux CI and tests use dev fixtures only; run of record stays on Windows. Acceptance: the ledger_cpp tests and `mg_ledger validate` output are unchanged on Windows; the tools build on Linux; `ctest -R \"^(ledger_cpp\.r7_portable)$\"` passes."

Plan of record: `docs/lab/engineering/rounds/round7/round7-plan.md`, section "L2". Predecessor MG-986 (the seam,
`include/midigenesis/core/platform.h`, library `mg_platform`; same group branch).

Ordering constraint (lead brief 2026-12-07): chore C23 (slot-4) edits `tools/job_run` and `cmake/build_token.cmake`.
The tools/job_run part of this feature starts only after C23 is on main and merged into this branch. C23 landed on
main as ab0be97f3 (lead message 2026-12-07 3:05 EST) and was merged into the group branch before the job_run move.

## Clarifications

### Session 2026-12-07

Autonomous run: each answer is a reversible lead default.

- Q: Does runGit keep the narrow C runtime pipe on Windows, or move to the seam's wide pipe? → A: The seam's wide pipe (one code path with runProgram); for ASCII command text the shell receives the same command (cmd strips the added outer quote pair), which the validate and bind case sets confirm.
- Q: How is "validate output unchanged" proven beyond the case sets? → A: The pre-change mg_ledger binary (copied out of the slot build before the edit) and the new binary run `validate` on the same repository ledger; stdout, stderr and exit code are compared byte for byte and the result is recorded in the report (quickstart step).
- Q: Where does ledger_cpp.r7_portable live and what does it scan? → A: A cmake -P driver in tests/ledger_cpp, registered in tests/ledger_cpp/CMakeLists.txt; it scans every .cpp/.h of tools/ledger (and tools/job_run once moved, chosen by a list in the driver) for `_WIN32`, `windows.h`, `popen(`, `_popen(` and `_wpopen(` outside comments, and a SELFTEST mode plants a defect in a scratch copy.
- Q: Where does the job runner's Windows logic go on the seam? → A: A tree-owning runner `mg::platform::runOwnedTree(argc, argv)` in the platform seam: the Windows job-object code of tools/job_run/main.cpp (including C23's console-host and shared sccache server changes) moves unchanged into its own Windows implementation file, the POSIX exec into a POSIX file, and mg_job_run's main only calls it; the Windows command line stays the raw text after the runner's name.
- Q: If C23 is late, is the feature still recorded? → A: No; US2 stays open and the feature is reported incomplete (the lead decides whether to split the job_run part); nothing in tools/job_run is edited before C23 is on main.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The ledger tool has no operating-system branches of its own (Priority: P1)

The owner's execution ledger tool (`mg_ledger`) is used by every agent and gate. Its `_WIN32` branches (program
start in process.cpp; text line ends in reports.cpp; Windows path sort order in reports.cpp; native separators and
platform newlines in text.cpp; case-insensitive checklist order in validate.cpp; the Windows flag in bind.cpp; the
console encoding in text.cpp) move onto the seam, so a Linux build needs no patch and the Windows output stays
byte-identical.

**Why this priority**: mg_ledger validates every gate record; any output change on Windows would break the record.

**Independent Test**: the existing ledger_cpp expected-output case sets (`governance.r6_ledger_cpp_*`,
`governance.r6_mg_ledger_commands`, bind, reports, round, ci_evidence, baseline) pass unchanged, and
`mg_ledger --root <repo> validate` prints the same bytes before and after the change on the same ledger.

**Acceptance Scenarios**:

1. **Given** the Windows Release build after the change, **When** the ledger_cpp case sets run, **Then** every case
   matches its committed expected output (no expected file edited).
2. **Given** the current repository ledger, **When** the old and the new mg_ledger run `validate`, **Then** stdout,
   stderr and exit code are identical.
3. **Given** the sources of tools/ledger, **When** they are searched, **Then** there is no `_WIN32`, no `windows.h` and
   no direct C runtime pipe call (`popen`, `_popen`, `_wpopen`).

---

### User Story 2 - The job runner keeps its kill-on-close guarantee and builds on Linux (Priority: P2)

`mg_job_run` (chore C6, extended by chore C23) keeps a build token wrapper's process tree in one Windows job object
and execs the command elsewhere. Its Windows logic moves behind the seam (the tree-owning command runner
`mg::platform::runOwnedTree`), so the tool source has no `_WIN32`, while Windows behaviour is unchanged: kill on close,
console control handling, error mode set first, shared compiler servers and console hosts spared, the shared sccache
server pre-started outside the job, and the command's exit code.

**Why this priority**: needed for Linux build tokens (MG-988), but it shares files with chore C23, which must land first.

**Independent Test**: the existing mg_job_run tests (build token and job tests in tests/governance) pass unchanged on
Windows; the source scan of US1 covers tools/job_run.

**Acceptance Scenarios**:

1. **Given** chore C23 merged, **When** tools/job_run moves onto the seam, **Then** the build-token and job-run CTests
   pass unchanged and tools/job_run has no `_WIN32`.
2. **Given** chore C23 not merged when everything else is done, **Then** this story stays open (tasks unticked and
   reported), and tools/job_run is not edited.

### Edge Cases

- A git or Spec Kit argument with `"` or `%` is still refused on Windows (exit -1), as before.
- mg_job_run without a command prints its usage line and exits 2 on both platforms; on POSIX a command that cannot be
  started prints the exec error and exits 127, as before the move.
- A non-ASCII repository path: git now starts through the wide pipe (as runProgram already did); ASCII paths give the
  same command text as before.
- Checklist file names differing only in case keep the Windows order (lowercase key) and the POSIX order (byte order).
- Console encoding: Windows keeps the cp1252 rule of the Python original (a character outside cp1252 fails the
  write); POSIX writes UTF-8 and refuses lone surrogates.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: tools/ledger MUST link `mg_platform` (not mg_core) and use the seam for program start, line ends, the
  case-insensitive file-name rule and the Windows flag; no `_WIN32` remains in tools/ledger.
- **FR-002**: `mg_ledger` output (stdout bytes, files written, exit codes) MUST be unchanged on Windows for every
  committed ledger_cpp case and for `validate` on the repository ledger.
- **FR-003**: The tooling-portable allowlist (`tools/repo_check/checks/tooling_portable.cpp`) MUST stay exact: the
  `tools/ledger/process.cpp` shell-launch entry is removed once the file no longer starts a shell itself, and the
  `tools/job_run/main.cpp` entry once the runner lives in the seam.
- **FR-004**: tools/job_run MUST move onto the seam only after chore C23 is merged; its Windows job-object behaviour
  (kill on close, console control handling, error mode, shared compiler servers and console hosts spared, shared sccache
  server pre-started outside the job, the child command line taken as the raw text after the runner's own name, exit
  code) is unchanged.
- **FR-005**: CTest `ledger_cpp.r7_portable` MUST fail when tools/ledger or tools/job_run contains
  `_WIN32`, `windows.h` or a direct C runtime pipe call, and MUST prove this with a planted file (self-test).
- **FR-006**: The tools MUST build on Linux from the same commit without patches (recorded as not run when the host has
  no Linux toolchain, never as a pass).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 occurrences of `_WIN32` in tools/ledger (was 14 lines in 5 files: process.cpp 7, reports.cpp 3, text.cpp 2, validate.cpp 1, bind.cpp 1).
- **SC-002**: 100% of the ledger_cpp case sets pass with no expected file changed.
- **SC-003**: old and new `mg_ledger validate` on the repository ledger: identical stdout, stderr and exit code.
- **SC-004**: `ctest -R "^ledger_cpp\.r7_portable$"` passes, and its planted defect is detected.
- **SC-005**: tools/job_run: 0 `_WIN32` (was 1 branch with the whole Windows runner), and CTest `governance.job_run` (12 cases) and `governance.build_token` pass with no expected output or case edited.

## Assumptions

- The seam of MG-986 provides every needed answer; the job-runner tree primitive is added to the seam in this feature
  (US2) because only mg_job_run needs it.
- The Python-semantics rules of the ledger port (cp1252 console, os.linesep, PureWindowsPath ordering) are platform
  traits, expressed through `mg::platform::kWindows`, `kTextNewline` and `kCaseInsensitiveFileNames`.
- Linux builds use dev fixtures only; no Linux toolchain is installed on this host's WSL (checked 2026-12-07).
