# Feature Specification: No-Python policy test, narrow exceptions and Python build coupling retired

**Feature Branch**: `specs/r8-next` (spec folder `specs/1084-mg-1084-no-python-policy-retirement`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1084 (Round 8, handle F35-C, acceptance R8F35-AC04, AC05, AC06; start X06). Allocation row: "no-Python
policy test (only .specify/ and the Ableton path), exceptions, retirement of find_package(Python3) and
PYTHONDONTWRITEBYTECODE". Predecessors MG-1083 (family D converted), MG-1048 (stats oracle parity), MG-1050 (theory
oracle parity), MG-1085 (entry retirements). Shared-file order: S5 (root CMakeLists.txt, last after MG-1081) and S7
(tests/CMakeLists.txt and the test layout, last after MG-1083). Planning note
`docs/lab/engineering/rounds/round8/planning/F35-native-python-closure.md` §4 steps 5-6.

Measured on `2aff5be49` (read-only, holdout pruned): 298 tracked Python files (`tests/r6` 115, `docs/lab` 109,
`scripts/experiments` 58, `tests/evidence` 6, `.specify/scripts` 6, `tests/scripts` 2, `tools/daw` 1,
`specs/rp-158-round6-inventory` 1); `find_package(Python3)` in `tests/core`, `tests/governance` and `tests/mcp`
CMakeLists; `Python3_EXECUTABLE` named in 40 test CMake files; the root CMakeLists.txt sets
`PYTHONDONTWRITEBYTECODE=1` on every test (MG-769 amendment 001, FZ-02 safeguard 2); the Windows and macOS CI
workflows install Python and pass it to CMake.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where do the policy check, its exception file and its tests live? → A: One read-only repository-check subcommand
  (`python-policy`) beside MG-1082's `python-census`, reading `tests/governance/r8/python_exceptions.tsv`; registered
  as `governance.r8_no_python` with the planted self-test `governance.r8_no_python_selftest`.
- Q: How does the check see test command lines without running a build inside the check? → A: The registered test
  passes the build's test listing (`ctest --show-only=json-v1` from the build tree, written by a `cmake -P` driver
  before the check) to the check as a file; the check reads only that file and the tracked-file list.
- Q: Does the policy replace MG-1082's census check? → A: No. The census stays as the per-file record; the policy is
  the closing guard and fails on any census row that is not gone, an allowed exception or historical (FR-011).
- Q: May a test run the Ableton host script? → A: No. The exception admits the file only; no build file, test or CI
  step may run it (it runs inside Ableton Live). A test naming it with an interpreter is an FR-002 finding.
- Q: Which CI steps stop installing Python? → A: Every setup-python step and every Python path passed to CMake in
  `windows-ci`, `linux-ci` and `macos-ci`; a later docs-only CI job of the parked documentation system (CLAUDE.md
  owner amendment 2026-12-09/10) is added by its own feature and is not a product job.

## User Scenarios & Testing *(mandatory)*

The users are the owner (the "all C++ except Spec Kit" direction of 2026-12-07), engineers adding tests or tools,
and reviewers who need to know that no product build, test or CI step depends on Python.

### User Story 1 - Policy test rejects any active Python (Priority: P1)

An engineer who adds a Python file anywhere outside the allowed places, or registers a test whose command runs a
Python interpreter, sees one named governance test fail and say which file or test broke the rule.

**Why this priority**: R8F35-AC04; without the guard Python returns silently after the retirement.

**Independent Test**: on a planted tree with one active `.py` outside the allowed places and one test command naming
a Python interpreter, the policy check fails and names both; on the real tree it passes.

**Acceptance Scenarios**:

1. **Given** the tree after the retirement, **When** the policy check runs, **Then** it passes with 0 findings.
2. **Given** a planted `.py` file outside the allowed places, **When** the check runs, **Then** it fails and names the
   file.
3. **Given** a planted test whose command line names a Python interpreter (`python`, `python3`, `py`, a path ending
   in `python.exe`, or `Python3_EXECUTABLE`), **When** the check runs, **Then** it fails and names the test.
4. **Given** a `.pyw` or upper-case `.PY` file, **When** the check runs, **Then** it is treated as Python.

---

### User Story 2 - Exceptions are narrow and checked (Priority: P1)

The only allowed Python is Spec Kit's scripts under `.specify/` and the Ableton host script under
`tools/daw/ableton/`. A stale exception (one that admits no file) or a new exception not in the approved set fails.

**Why this priority**: R8F35-AC05; a wide or stale exception reopens the door the policy closes.

**Independent Test**: planted exception list with one extra entry and one entry whose path no longer exists; the
check fails on both.

**Acceptance Scenarios**:

1. **Given** the exception list, **When** the check runs, **Then** every entry admits at least one tracked file and
   names its approval reference.
2. **Given** an entry outside the approved set, **When** the check runs, **Then** it fails with "unapproved
   exception".
3. **Given** an entry that admits no file, **When** the check runs, **Then** it fails with "stale exception".
4. **Given** the parked documentation-system exception (CLAUDE.md, owner 2026-12-09 and 2026-12-10), **When** the
   check runs, **Then** it is listed as not active and admits no file.

---

### User Story 3 - Python build coupling retired (Priority: P2)

After the last Python consumer is gone, the build no longer looks for a Python interpreter, no test gets
`PYTHONDONTWRITEBYTECODE`, and CI no longer installs Python for the product build and tests.

**Why this priority**: R8F35-AC06; leftover coupling keeps a dead dependency and confuses readers.

**Independent Test**: a configure and the targeted test run on a machine path with no Python on PATH succeed; a text
search finds no `find_package(Python3`, `Python3_EXECUTABLE` or `PYTHONDONTWRITEBYTECODE` in build files or
workflows outside the allowed places; every reference the retired lines had is still reachable in git history and
named in the retirement record.

**Acceptance Scenarios**:

1. **Given** the change, **When** the build configures with no Python on PATH, **Then** configure, build and the
   Release tests pass.
2. **Given** the retirement record, **When** a reviewer reads it, **Then** each removed line has its old file, line,
   commit and the reason it is safe (no consumer left), and each assertion of a removed check is kept by a named
   native test.

### Edge Cases

- A `.py` under `specs/` (historical spec folders, for example `specs/rp-158-round6-inventory`): spec folders are
  never edited before X06 and their own retirement amendment; such a file is allowed only as `historical` when no
  build file, test, CI step or tool runs it, and it is listed with its sha256 in the exception file's historical
  section. A historical file that becomes active fails.
- Research-owned Python under `docs/lab/` (F36, retired by research commits, not by this feature): the policy test
  does not pass until research's retirement lands; the feature waits for it (dependency), it never deletes research
  files.
- Frozen run inputs under `scripts/experiments/` (named in `frozen.json`): retired by MG-1082/MG-1085 after X06; this
  feature only checks that none is left.
- `PYTHONDONTWRITEBYTECODE` is also asserted by the freeze-environment test (`tests/evidence/freeze_env`): that
  record check reads a frozen record and is kept as a reader of history, not as a setter; only the setter in the
  root CMakeLists.txt is removed.
- A text file that only mentions Python (docs, comments): not a finding; only tracked files with a Python extension and
  test commands count.
- The REAPER Lua host script: not Python, allowed separately.
- A test that runs the Ableton host script with an interpreter: an FR-002 finding (the exception admits the file
  only; it runs inside Ableton Live).
- The test listing cannot be read: the check exits with its own error status, never a pass.
- Holdout paths: never listed, read or walked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A governance policy check (`governance.r8_no_python`) MUST fail when any tracked file with a Python extension (`.py`, `.pyw`, any
  letter case) lies outside the allowed places, naming each file.
- **FR-002**: The policy check MUST fail when any registered test's command line or launcher names a Python
  interpreter (`python`, `python3`, `py` launcher, a path ending in `python` or `python.exe`, or the
  `Python3_EXECUTABLE` variable), naming each test.
- **FR-003**: The allowed places MUST be exactly the approved exception classes of CLAUDE.md and the MG-1082 census:
  `spec-kit` (`.specify/`), `daw-host` (`tools/daw/ableton/`), `stats-oracle` (the stats parity oracle until
  `governance.r6_stats_parity` covers every method), `theory-reference` and `citations`, plus `historical` files listed
  with sha256 and never run (wherever the census keeps them: `docs/lab/`, `scripts/experiments/`, `specs/`). The parked
  documentation-system exception is listed as not active and admits no file. (Lead alignment 2026-12-12: the first
  draft named only three places and would have contradicted CLAUDE.md's stats-oracle, theory-reference and citations
  allowances; the census already uses these five.)
- **FR-004**: The exception list MUST be one committed file; each entry names its path pattern, its approval reference
  (owner direction or CLAUDE.md rule) and its class (`spec-kit`, `daw-host`, `stats-oracle`, `theory-reference`, `citations`, `historical`, `parked`). The check MUST
  fail on an unapproved entry, a stale entry (admits no file) and a historical file whose sha256 changed or which
  became active.
- **FR-005**: The check MUST have registered planted negative cases (`governance.r8_no_python_selftest`) for FR-001,
  FR-002 and FR-004 that pass only when the check fails and names the planted item.
- **FR-006**: Once the policy check passes on the tree, `find_package(Python3)`, every `Python3_EXECUTABLE` use and
  the `PYTHONDONTWRITEBYTECODE` setter MUST be removed from build and test files, and the `windows-ci`, `linux-ci`
  and `macos-ci` workflows MUST drop every setup-python step and every Python path passed to CMake; any later docs-only CI job of the parked documentation system is
  outside this rule.
- **FR-007**: A retirement record MUST list each removed coupling line (file, line, last commit) with the reason it is
  safe and, for each removed check, the native test that keeps its assertions (R8F35-AC06).
- **FR-008**: The gate's default steps (configure, build-release, test-release, core-configure, core-build-release,
  core-test-release) MUST pass with no Python interpreter on PATH and `Python3_EXECUTABLE` unset; the gate log records
  the PATH used.
- **FR-009**: The check MUST run without Python, offline, read only the tracked tree, and never walk holdout paths.
  The tree test `governance.r8_no_python` MUST be registered only in the change where it passes on the tree (after
  every predecessor retirement); the self-test may land earlier.
- **FR-010**: This feature MUST NOT delete research-owned files, frozen records or spec folders; it MUST NOT edit gated
  spec folders, `.autonomy/`, `tools/ledger/repath.cpp` or the registration list.
- **FR-011**: The MG-1082 Python census (`governance.r8_python_census`) and this policy MUST agree: every census row
  is either gone, `exception` in an allowed place, or `historical`; a disagreement fails the policy check.

### Key Entities

- **Exception entry**: path pattern, class, approval reference, active flag.
- **Historical entry**: path, sha256, spec folder, reason.
- **Retirement row**: file, line, removed text, last commit, reason, keeping test.
- **Finding**: kind (`python-file`, `python-test`, `unapproved-exception`, `stale-exception`, `historical-changed`,
  `historical-active`, `census-mismatch`, `retirement-invalid`), path or test name.

## Success Criteria *(mandatory)*

- **SC-001**: 0 tracked Python files outside the allowed places; 0 tests that run a Python interpreter.
- **SC-002**: 100% of planted negatives (active file, interpreter test, unapproved, stale, changed historical) fail
  the check and are named.
- **SC-003**: 0 occurrences of the Python package lookup, interpreter variable or bytecode setter in build files and
  product CI steps.
- **SC-004**: Configure, build and Release tests pass on a machine path without Python.
- **SC-005**: 100% of removed lines and checks appear in the retirement record with a reason and a keeping test.

## Assumptions

- Start X06: the runs of record are closed, so frozen run inputs may be retired by MG-1082/MG-1085.
- MG-1083, MG-1048, MG-1050 and MG-1085 have passed; research's F36 retirement of docs/lab Python has landed.
- The Ableton host script lives at `tools/daw/ableton/MidiGenesisCheck/__init__.py` (MG-1020).
- Spec Kit stays Python (owner direction 2026-12-07, CLAUDE.md).
