# Feature Specification: MG-1083d family D slice D (pipeline and process helpers) dispositions

**Feature Branch**: `round8/mg-1083bcd-famd`
**Created**: 2026-12-10
**Status**: Draft
**Input**: MG-1083 follow-up slice D (Round 8 F35-B; id allotted by the lead under cycle-time rule 7, 2026-12-10,
reversible). Rows of `tests/governance/r8/family_d.tsv` naming MG-1083d, plus the pipeline fixture helper in the same
folder.

## Scope

Nine family D Python files, all helpers (no file in the slice is a test that CTest starts):

| File | Role today | Disposition |
|---|---|---|
| `tests/r6/process/planted.py` | former MG-652 scratch-repository helper; no caller since MG-840 ported it to `tests/r6/process/planted.cmake` and MG-873 retired its last user | retired (deleted) after a caller proof |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/e81.py` .. `e87.py` (7) | per-entry analysis plug-ins that the retained experiment runner loads inside the planted pipeline roots of the evidence pipeline tests | stay; census `pending MG-1085` (the per-entry analysis migration) |
| `tests/r6/pipeline/orchestrator/fixtures/analyses/_common.py` | shared code of those plug-ins (mapped to MG-1083c today) | stays with them; census `pending MG-1085` |

The slice's tests (evidence.r7_release, evidence.r7_reproduce*, evidence.r7_cleanroom, evidence.r7_run_all) are
started by `tests/r6/r7/*_check.py` files that the map assigns to MG-1083c; slice D changes no test registration.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended default, recorded as a reversible lead decision.

- Q: Should planted.py be converted rather than deleted? → A: Deleted; tests/r6/process/planted.cmake already carries its function (MG-840) and nothing calls it, so there is no assertion to map.
- Q: Which successor owns the pipeline fixture analyses? → A: MG-1085 (per-entry analysis migration), the same successor MG-1083b used for the runner fixtures.
- Q: Do historical mentions of planted.py in docs, older specs and CMake comments change? → A: No; gated specs and docs stay as written; only live data rows and the allowance change. The two CMake comments that call it "the former Python helper" stay true.
- Q: Which tests prove the slice? → A: governance.r8_python_census(_selftest), governance.no_python_tooling, the governance and docs set, and the evidence.r7_release, evidence.r7_reproduce*, evidence.r7_cleanroom and evidence.r7_run_all tests that load the fixtures.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Retire the dead process helper (Priority: P1)

The Round 8 owner reading the Python census sees `tests/r6/process/planted.py` gone, with a recorded proof that nothing
starts or imports it, and the temporary allowance that named it removed from the no-Python-tooling check.

**Why this priority**: it is the only real Python removal in the slice.

**Independent Test**: the caller proof file lists zero callers; the census and no-Python-tooling checks pass without the
file and without its allowance.

**Acceptance Scenarios**:

1. **Given** the tree before the change, **When** every tracked file is searched for the helper's path and module name,
   **Then** the only hits are comments, census and map rows, the allowance and historical records (no import, no
   command line), and the proof lists each hit with its kind.
2. **Given** the helper deleted and its allowance removed, **When** the census check and the no-Python-tooling check
   run, **Then** both report OK and neither names the helper.

### User Story 2 - Hand the pipeline fixture analyses to the analysis migration (Priority: P2)

The census shows the eight pipeline fixture analysis files as pending MG-1085 (the feature that migrates per-entry
analyses off Python), matching the runner fixture analyses that MG-1083b handed over, so family D no longer holds them.

**Why this priority**: the files cannot leave Python before the runner that loads them does; the right owner is the
analysis migration.

**Independent Test**: the census lists the eight files with `pending MG-1085`; the family D map has no row for them;
the census check passes.

**Acceptance Scenarios**:

1. **Given** the census and map after the change, **When** the census check runs, **Then** it reports OK, the eight
   files are `pending MG-1085`, and family D has no MG-1083d row left.
2. **Given** the pipeline evidence tests that load the fixtures, **When** they run on the changed tree, **Then** they
   pass as before (no fixture byte changed).

### Edge Cases

- A Python file added later that imports `planted` must fail the no-Python-tooling check as not allowed (no stale
  allowance hides it).
- The removed allowance must not leave the allowlist's own well-formedness self-check failing.
- The reconciliation table's consumer column, derived from the tree, must be updated where it named a removed or moved
  file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The slice MUST record a caller proof for `tests/r6/process/planted.py` (every tracked reference, its kind)
  before the file is deleted; the search covers the path and the module name (`import planted`, `from planted`), and a
  hit of kind import or command blocks the deletion.
- **FR-002**: `tests/r6/process/planted.py` MUST be deleted and its temporary allowance removed from the
  no-Python-tooling check's list; the check's self-test MUST still pass.
- **FR-003**: The eight pipeline fixture analysis files MUST be recorded in the Python census as `pending MG-1085` with a
  reason naming the runner that loads them; their bytes MUST NOT change.
- **FR-004**: The family D map MUST drop the nine rows; the slice table MUST drop the MG-1083d row and keep a dated
  completion comment.
- **FR-005**: The reconciliation table's consumer values MUST equal what the census check derives from the tree.
- **FR-006**: No registration, deviation, frozen, gated-spec or pinned-doc file, no live `scripts/experiments/` Python and
  no holdout path is read or changed; historical mentions of the deleted helper in docs and older specs stay as written.

### Key Entities

- **Caller proof**: one line per tracked reference to the helper: path, line, kind (comment, census row, map row,
  allowance, historical record, import, command).
- **Census row**: path, class (`pending`), successor (`MG-1085`), reason.

## Success Criteria *(mandatory)*

- **SC-001**: The caller proof lists zero imports and zero command lines for the deleted helper.
- **SC-002**: The census check, its self-test, the no-Python-tooling check and its self-test all pass after the change.
- **SC-003**: Family D holds no MG-1083d row; the census lists 8 more `pending MG-1085` rows and one fewer file.
- **SC-004**: The pipeline evidence tests that load the fixtures (evidence.r7_release, evidence.r7_reproduce*,
  evidence.r7_cleanroom, evidence.r7_run_all) and the governance and docs tests pass on the slot build, except the
  brief's listed known failures.

## Assumptions

- MG-1085 (per-entry analysis migration, R8F31-C) is the accepted successor for fixture analyses, as already used by
  MG-1083b for the runner fixtures; if MG-1085 refuses them, the lead reassigns them (open item).
- The no-Python-tooling allowance shows a temporary entry that matches no file as an informational "resolved" line, not
  a defect, so removing it is a cleanup, not a fix.
