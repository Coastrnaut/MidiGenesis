# Feature Specification: MG-965 reconciliation and thin wrapper replacement

**Feature Branch**: `round8/mg-1081-1085-realrun` (group G18; spec folder `specs/1082-mg-1082-mg-965-reconciliation-thin-wrapper`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1082 (Round 8, handle F35-A, group G18, wave 4, start X06; branch only). Master plan R8F35 ("per-script
census active native vs approved exception vs retired; MG-965 T007-009/T013/T018 actual status; Paper v1 native stats
only if active, historical differences explicit; remove Python-style wrappers once no consumers") and acceptance
R8F35-AC01 (census) and R8F35-AC03 (Paper v1). Dependencies MG-1015 (42-entry crosswalk), MG-1081. Files named by the
plan: scripts/experiments/{run_experiment,studio,evidence,freeze,corpus,smf}.py and tests/governance/r7/thin_wrappers_*.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: Where do the census and the reconciliation record live, and what runs their checks? → A: Engineering-owned files
  under `tests/governance/r8/` (`python_census.tsv`, `mg965_reconciliation.tsv`); one read-only repository-check
  subcommand (`python-census`) checks both and the thin-wrapper cross-check, registered as `governance.r8_python_census`
  with a planted self-test `governance.r8_python_census_selftest`.
- Q: What counts as a consumer of a Python module in FR-001/FR-002? → A: A tracked file outside `specs/`, `.autonomy/`,
  `docs/lab/` and the census files themselves whose text has `import <module>`, `from <module> import` or
  `<module>.py`; the scan reads the tracked-file list given to the check (no version-control call inside the test).
- Q: Is the Paper v1 statistics script active? → A: No: no build, test, CI step or current runbook runs
  `docs/lab/paper/exp/` (the X1 census test runs the C++ command). Its 9 functions are therefore reported as "not
  active" with their native counterpart; per R8F35 ("Paper v1 native stats only if active") the old-versus-native
  comparison is a one-off finding report on hand inputs plus the committed X8 inputs where they apply, run once by hand,
  not a CTest; the Paper v1 files stay byte-unchanged and their retirement is research's decision (open item).
- Q: Does this feature delete any Python? → A: No file is deleted here: every candidate still has a consumer
  (smf.py, validity.py and freeze.py are imported by family D tests and entry analyses; studio.py and run_experiment.py
  are the runner path). Removal belongs to MG-1083/MG-1084/MG-1085 as named by the census successor ids.
- Q: How is a census class assigned for the docs/lab Python? → A: Research-owned one-off tools with no build or test
  caller are "historical" (successor: the Round 8 lab-tool features or retirement by research); any that a CMake file
  or test runs is "pending" with its successor id.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, research and QA reviewers who must decide, for every Python file still in the
repository, whether it is already replaced by a native command, an approved exception, still in use and waiting for a
named Round 8 feature, or historical; and who must see the true state of MG-965's parked removals instead of tasks that
read "closed" while the Python is still there.

### User Story 1 - MG-965 reconciliation record (Priority: P1)

A reviewer opens one record and sees, for each of MG-965's tasks T007 (smf.py), T008 (validity.py moved sections),
T009 (freeze.py), T013 (silent-default and raise map) and T018 (studio.py and run_experiment.py residual narrowing):
what the tasks file says (ticked, "closed, moved" by amendments 001-003), the actual state on this branch (file still
present, its byte size and sha256), its current consumers (each consuming file found by a repository text search), the
owner decision it rests on, and the successor Round 8 feature that removes it.

**Why this priority**: R8F35 asks for the "actual status" of these tasks first; every later removal depends on it.

**Independent Test**: the record lists all five tasks; each named file exists or is marked removed; a check recomputes
the consumer lists and the hashes and fails on any difference.

**Acceptance Scenarios**:

1. **Given** this branch, **When** the reconciliation check runs, **Then** each of the five tasks has a row with tasks
   state, actual state, consumers, decision and successor, and the recomputed consumers and hashes equal the record.
2. **Given** a planted record whose consumer list misses one importer, **When** the check runs, **Then** it fails and
   names the task and the missing consumer.
3. **Given** MG-965's gated spec folder, **When** this feature lands, **Then** that folder is byte-unchanged.

---

### User Story 2 - Per-script Python census (Priority: P1)

A reviewer runs one command and gets every tracked Python file of the repository with exactly one class: native
successor exists (with the successor command and its parity test), approved exception (with the approval reference),
active pending conversion (with the successor MG id), or historical (kept for the record, never executed by a build or
test). An unlisted Python file, a listed file that no longer exists, a missing reason or a pending row without a
successor id is a defect.

**Why this priority**: R8F35-AC01: "every active script native, approved exception or blocked; unknown not silently
ignored".

**Independent Test**: the census check passes on the real tree; planted unknown, stale, unclassified and
successor-less rows each fail with their own named defect.

**Acceptance Scenarios**:

1. **Given** the real tree, **When** the census check runs, **Then** every tracked Python file has exactly one census
   row and the check reports the count per class and passes.
2. **Given** a planted extra Python file with no row, **When** the check runs, **Then** it fails with "unknown" and the
   path.
3. **Given** a row for a file that is not tracked, **When** the check runs, **Then** it fails with "stale" and the path.
4. **Given** a "pending" row without a successor MG id, or a row whose class is not one of the four, **When** the check
   runs, **Then** it fails naming the row.
5. **Given** an "exception" row outside the approved exception set (Spec Kit, the DAW host script, the stats parity
   oracle, the independent theory reference, citations.py), **When** the check runs, **Then** it fails as
   "unapproved exception".

---

### User Story 3 - Thin wrapper retention list follows the census (Priority: P2)

The Round 7 thin-wrapper check keeps scanning scripts/experiments, but its retention list no longer carries open-ended
"until the post-runs Round 8 feature" reasons: every retained file names its census class and successor MG id, and a
retained file that the census calls native or historical is refused, so the retention list can only shrink.

**Why this priority**: "thin wrappers replaced" (plan scope) without moving any logic before its native successor is
proven.

**Independent Test**: the thin-wrapper check passes on the real tree; a planted retention row whose census class
disagrees fails.

**Acceptance Scenarios**:

1. **Given** the real retention list, **When** the thin-wrapper check and the census check run, **Then** both pass and
   each retained whole-file residual names a successor MG id that the census also names.
2. **Given** a retention row for a file the census classes as native or historical, **When** the census check runs,
   **Then** it fails as "retained but not pending".

---

### User Story 4 - Paper v1 statistics path (Priority: P2)

Research sees, for the Paper v1 statistics still computed by the Paper v1 experiment scripts, whether each calculation
is active, which native statistics command covers it, and, for the active ones, the result of running both on the
recorded Paper v1 inputs: equal, or a listed difference. No Paper v1 number or historical result changes.

**Why this priority**: R8F35-AC03; the inventory review (Q10) agreed that a difference is a finding, never a silent
change.

**Independent Test**: the comparison report lists every statistic function of the Paper v1 statistics script with its
status; each active one has a comparison outcome; historical files are byte-unchanged.

**Acceptance Scenarios**:

1. **Given** the Paper v1 statistics script and its recorded inputs in the repository, **When** the comparison runs,
   **Then** each active calculation reports equal or a difference with both values.
2. **Given** a planted wrong native value, **When** the comparison runs, **Then** it reports a difference (the
   comparison is not vacuous).
3. **Given** the Paper v1 result files, **When** this feature lands, **Then** they are byte-unchanged.

### Edge Cases

- The frozen evidence worktrees and the frozen bin-root keep their own copies of the Python; nothing here reads or
  changes them.
- A Python file under `out/` or a gitignored folder is not tracked and is out of the census.
- `__init__.py` package markers count like any other tracked Python file.
- A Python file that is both a stats parity oracle and an importer of other experiment Python is classed as an exception
  only for itself; its imports are separate rows.
- The research-owned Paper v1 files are read, never edited; a needed change becomes an open item for research.
- The sealed holdout is never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A reconciliation record MUST list MG-965 T007, T008, T009, T013 and T018 with tasks-file state, actual
  state (file present or removed, byte size and sha256 of the bytes with CRLF normalised to LF, so the record is the same
  on every platform), the consuming files, the owner decision (amendments 001-003) and
  the successor Round 8 feature.
- **FR-002**: A check MUST recompute the consumers and hashes of FR-001 from the tree and fail, naming the task, on any
  difference.
- **FR-003**: A census file MUST hold one row per tracked Python file (extensions `.py` and `.pyw`, any letter case, as
  listed by the tracked-file index) with path, class (native, exception, pending,
  historical), reason, and the successor (native command and parity test for native, approval reference for
  exception, MG id for pending).
- **FR-004**: A census check MUST compare the census with the tracked Python files and report the defects unknown,
  stale, unclassified, pending-without-successor, unapproved-exception, empty-reason, duplicate, reconciliation-drift,
  reconciliation-missing, retained-but-not-pending, retention-mismatch and retention-untagged; it passes only with
  none. An input file that cannot be read is an error (its own exit status), never a pass and never a defect count.
- **FR-005**: The approved exception set MUST be exactly: Spec Kit scripts, the DAW host script, the stats parity oracle
  (until the native parity test covers every method), the independent theory reference and citations.py; the
  documentation-system exception is listed as not yet active and admits no file.
- **FR-006**: The thin-wrapper retention list MUST name, for each retained file, its census class and successor MG id;
  the census check MUST cross-check them.
- **FR-007**: A Paper v1 comparison report MUST list each statistics function of the Paper v1 statistics script with
  active or not, the native counterpart, and for active ones the comparison outcome on the recorded inputs.
- **FR-008**: The checks of FR-002, FR-004 and FR-006 MUST have planted negative cases that fail.
- **FR-009**: No Python file is deleted by this feature unless its census class is native with a passing parity test
  and no consumer remains; the stats parity oracle is never deleted.
- **FR-010**: MG-965's spec folder, registration and deviation files, frozen records, pinned docs and research-owned
  Paper v1 files MUST stay byte-unchanged.
- **FR-011**: Every check (the one-off Paper v1 report is not a check) is offline, reads only the tracked tree (never the holdout), and runs without Python.

### Key Entities

- **Reconciliation row**: task id, file, tasks state, actual state, size, sha256, consumers, decision, successor.
- **Census row**: path, class, reason, successor.
- **Paper v1 comparison row**: function, active, native counterpart, inputs, old value, native value, outcome.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tracked Python files have exactly one census row; 0 unknown and 0 stale on the real tree.
- **SC-002**: Each of the 7 planted census defects and the planted reconciliation and retention defects is caught
  (100%).
- **SC-003**: All 5 MG-965 tasks have a reconciliation row whose recomputed consumers and hashes match.
- **SC-004**: Every statistics function of the Paper v1 script has a status, and each active one a comparison outcome;
  a planted wrong value is reported.
- **SC-006**: The census check finishes in under 5 seconds on the real tree.
- **SC-005**: 0 bytes change in MG-965's spec folder, registration/deviation files, frozen records and Paper v1 files.

## Assumptions

- "Tracked" means listed by the repository's file index at the checked revision.
- The Paper v1 recorded inputs are the files committed beside the Paper v1 scripts; anything only in `out/` is a
  limitation recorded in the report, not fetched.
- Successor ids: MG-1083 (family D Python tests), MG-1084 (no-Python policy and retirement), MG-1085 (entry
  retirements), and the Round 8 lab-tool features of the master plan for docs/lab Python.
