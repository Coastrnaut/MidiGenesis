# Feature Specification: Deleted tooling scripts stay deleted everywhere (MG-2739)

**Feature Branch**: `feat/mg-1083-2739-python-retire`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2739, extends the passed MG-869 (rule 8; source R8-466, R-IDEA-40263; full-review
AC-2..AC-4). AC-1: portability guard and no-Python-tooling guard with reasoned exceptions. AC-2, AC-3: covered by
other features (trace). AC-4 (R-IDEA-6015): register_layout_measure.py and source_register_replay.py were to move to
docs/lab/eng-support/tools/ but were deleted; only their absence from scripts/ is asserted."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A deleted tooling script cannot come back unnoticed (Priority: P1)

A maintainer who restores a deleted tooling script (for example `register_layout_measure.py` under
`docs/lab/eng-support/tools/`, the place the consolidation plan once named) sees `governance.r6_no_python_tooling`
fail and name the file, even though `docs/lab/` is an allowed place for research Python.

**Why this priority**: the allowed places are whole folders; without a name rule a deleted script could return there
and the record "deleted, not moved" would silently become untrue.

**Independent Test**: `governance.r6_no_python_tooling_selftest` passes with the new planted cases;
`governance.r6_no_python_tooling` passes on the tree.

**Acceptance Scenarios**:

1. **Given** a planted `docs/lab/eng-support/tools/register_layout_measure.py`, **When** the check runs, **Then** it
   fails with `[deleted-returned]` naming the file and the deleted script.
2. **Given** a planted `docs/lab/x/source_register_replay.py` or `tests/r6/runner/ledger.py` (inside allowed places),
   **When** the check runs, **Then** each fails with `[deleted-returned]`.
3. **Given** a file whose name only contains a deleted name (`my_ledger.py`, `ledger.pyx`), **When** the check runs,
   **Then** it is not a `[deleted-returned]` hit.
4. **Given** the tree, **When** the check runs, **Then** no `[deleted-returned]` defect and the OK line is unchanged.

---

### User Story 2 - Each acceptance item of the source is traced (Priority: P2)

A reviewer finds, in this feature's folder, where each of AC-1..AC-4 is met: the portability guard
(`governance.r6_tooling_portable` and `_selftest`, MG-868), the reasoned exception check (`allowlist-well-formed`
self-test case: unique paths, non-empty reasons, known successors), the features that own the mg_repo_check
subcommands, mg_ledger, gate preset and `cmake -P` drivers (AC-2), the single no-Python contract (AC-3), and the
disposition of the two one-off scripts (AC-4).

**Independent Test**: `trace.md` names a test or file for every AC; the named tests exist in the registrations.

### Edge Cases

- Name match is on the file name only (last path part), compared case-insensitively, whole name.
- The docs rule (`[deleted-script-in-docs]`) keeps its current list; `source_register_replay.py` joins only the new
  name rule, so the docs rule's results do not change.
- `docs/lab/` pages that mention deleted names stay allowed (history), as today.

## Clarifications

### Session 2026-12-12

- Q: Does the name rule apply to every file type or only Python and PowerShell files? → A: every listed file (the deleted names all end in .py or .ps1, so in practice only those), so a renamed extension case such as `LEDGER.PY` is caught too (case-insensitive; lead default).
- Q: Should the two one-off scripts be restored under docs/lab/eng-support/tools/ as the old plan said? → A: no; the record is corrected (deleted, not moved) and guarded, because restoring would add Python with no caller against the C++-first rule (reversible lead decision under the overnight authorization).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The no-python-tooling check MUST report `DEFECT <path>:1 [deleted-returned] <name> was deleted by
  <feature> (successor: <successor>)` for every listed file whose name equals a deleted script, wherever it is.
- **FR-002**: The deleted-name list MUST hold MG-869's 14 scripts plus `source_register_replay.py` (MG-854), each with
  the feature that deleted it and its successor (`none` for the two one-off measurements).
- **FR-003**: The self-test MUST include the three planted cases of US1 and the two non-hit names.
- **FR-004**: No allowlist entry is added, removed or loosened; CTest names, pass patterns and the OK line format
  stay the same.
- **FR-005**: `trace.md` in the feature folder MUST map AC-1..AC-4 to tests or owning features, and
  `disposition.md` MUST record for both one-off scripts: deleted (not moved), deleting commit, no caller, successor
  none.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted restored scripts fail with `[deleted-returned]`; 2 of 2 look-alike names do not.
- **SC-002**: the real tree passes with 0 `[deleted-returned]` defects.
- **SC-003**: 4 of 4 acceptance items traced.

## Assumptions

- Checked on the tree: no tracked file has a deleted script's name (git ls-files).
- The two one-off scripts had no caller (scripts-consolidation-plan.md); deleting rather than moving was the
  executed choice (MG-869 T016/T017 at 74b1f78b6 for register_layout_measure.py; MG-854 at 174efe44e for
  source_register_replay.py). Restoring them would add Python against the C++-first rule, so the record is
  corrected instead of the files restored.
