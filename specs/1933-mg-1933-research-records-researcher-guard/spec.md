# Feature Specification: Drift check accepts matching markers; the keys check reads the technical report

**Feature Branch**: `feat/g-tooling-checks` (ledger id MG-1933)

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-1933 acceptance from .autonomy/ledger.json. AC-1: "Yes, for markers only. The drift check accepts valid r6
markers in the manuscript and fails when a marked number differs from its recorded table. It reads the tables and never
edits them. DRF-017 is changed from 'no marker' to 'markers present and matching'." AC-2: "The keys check reads
docs/lab/paper/manuscript.md and docs/lab/paper/technical-report.md. An arXiv id placed only in the technical report is
checked; a planted unknown id there fails." Started under owner decision 323.

## Background

`mg_evidence tables drift` (MG-911) compares the `<!-- r6:table -->` and `<!-- r6:num -->` regions of a manuscript with
rendered tables and writes nothing. The tests `governance.r6_drift_clean`, `_planted` and `_unmarked`
(tests/r6/paper/drift/drift.cpp, MG-973) already prove that a copy of the real manuscript with valid markers is clean
(DRF-001..007) and that a changed marked number is caught (DRF-008). But their assertion DRF-017 still says the
*real* manuscript must have no marker, so the day research adds markers the test fails even when they all match.

`mg_evidence sources check` (MG-1017), part `keys`, checks every DOI, arXiv id and citation key of `manuscript.md`
against the bibliography and the source register. Since the paper was split (REV-16), the technical report
`technical-report.md` holds text that the manuscript does not, and no tool checks its identifiers.

## Clarifications

### Session 2026-12-21

Autonomous defaults (reversible lead decisions under owner decision 323; nobody was asked).

- Q: What does DRF-017 assert now? → A: "Markers present and matching": a copy of the real manuscript with valid markers
  for the recorded (fixture) tables is clean, has full coverage and gives no warning. The old check of the real file as
  it is moves to a new assertion DRF-030.
- Q: What does DRF-030 do when the real manuscript has markers? → A: It reports how many it found and does not judge
  them: the rendered tables of record are made from run results outside the repository and are not committed, so they
  cannot be compared in CTest. With no marker it keeps the old assertion (clean, coverage 0, the no-marker warning).
- Q: Is the technical report required? → A: No. When `technical-report.md` is in the paper folder it is read; when it is
  absent the check behaves exactly as before (the MG-663 oracle fixtures have none, so the equivalence test is unchanged).
- Q: How is an identifier found only in the technical report shown? → A: As one identifier row with the same kind, id and
  status rules, its manuscript `lines` empty and a new `report_lines` list of its technical-report lines. Rows found
  only in the manuscript are unchanged (no `report_lines` field).
- Q: Which test runs DRF-017, DRF-030 and DRF-031, now that Phase 2 D3 (2026-12-15) removed the `governance.r6_drift_*`
  registrations? → A: A new small CTest script test, `evidence.r8_drift_markers`, beside the sources tests. It runs
  `mg_evidence tables drift` as a subprocess on planted copies under its scratch folder. The retired program
  tests/r6/paper/drift/drift.cpp is not revived (its 40-position study is historical) and not edited.
- Q: Are research files edited? → A: Never. Both tests use synthetic or planted copies; the real manuscript is read only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Matching markers in the manuscript are accepted (Priority: P1) [AC-1]

**Independent Test**: CTest `evidence.r8_drift_markers` (DRF-017, DRF-018, DRF-030, DRF-031, DRF-032).

**Acceptance Scenarios**:

1. **Given** a copy of the real manuscript with valid markers for the recorded tables, **When** the drift check runs,
   **Then** it is clean, coverage is 1 and there is no warning (DRF-017).
2. **Given** the same copy with one marked number changed, **When** the drift check runs, **Then** the outcome is
   `drift` and the changed number is named (DRF-031).
3. **Given** the real manuscript as it is, **When** the drift check runs, **Then** with no marker it is clean with the
   no-marker warning, and with markers it is reported (DRF-030); the real manuscript and the tables are unchanged
   (DRF-018).
4. **Given** the copy with one table cell changed inside a marked table, **When** the drift check runs, **Then** the
   outcome is `drift` (DRF-032).

### User Story 2 - The technical report's identifiers are checked (Priority: P1) [AC-2]

**Independent Test**: CTest `evidence.r8_sources_report` on a planted paper folder.

**Acceptance Scenarios**:

1. **Given** a paper folder whose technical report alone names a registered arXiv id, **When** the keys check runs,
   **Then** that id is a row with status `ok`, empty `lines` and its `report_lines`.
2. **Given** a technical report that names an unknown arXiv id, **When** the keys check runs, **Then** that row is
   `missing` and the keys status is `fail`.
3. **Given** a paper folder without a technical report, **When** the keys check runs, **Then** the result equals the
   result before this feature (the existing `evidence.r8_sources_keys` and equivalence tests stay green).

### Edge Cases

- An id named in both files: one row with both `lines` and `report_lines`.
- A technical report that cannot be read (a folder of that name): an input error like any other unreadable input.
- Markers under an appendix heading stay governed by `manuscript-markers` (MG-1120); unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The drift check and the keys check MUST stay read-only; no research file is edited by code or tests.
- **FR-002**: DRF-017 MUST assert that a copy of the real manuscript with valid markers is clean with coverage ratio 1
  and no warnings.
- **FR-003**: DRF-031 MUST assert that the same copy with one marked number changed has outcome `drift`.
- **FR-004a**: DRF-032 MUST assert that the copy with one cell of a marked table changed has outcome `drift`, and
  DRF-018 that the real manuscript and every table file have the same bytes after the run.
- **FR-004**: DRF-030 MUST check the real manuscript as it is: with no marker, clean, coverage 0 and the warning
  `no r6 marker in the manuscript`; with markers, it prints the number found and passes.
- **FR-005**: The keys check MUST read `technical-report.md` of the paper folder when it exists and MUST apply the
  same identifier patterns and status rules to it.
- **FR-006**: A row MUST carry `report_lines` (sorted line numbers) only when its id occurs in the technical report;
  `lines` stays the manuscript lines (empty when none).
- **FR-007**: CTest `evidence.r8_sources_report` MUST pass only when the report-only registered arXiv id is `ok` with
  empty `lines` and the right `report_lines`, and the unknown report-only arXiv id is `missing`.
- **FR-008**: With no technical report, the keys output MUST be byte-identical to before.

### Key Entities

- **Identifier row**: kind, id, lines, report_lines (new, optional), status, reason.

## Success Criteria *(mandatory)*

- **SC-001**: `evidence.r8_drift_markers` passes with DRF-017, DRF-018, DRF-030, DRF-031 and DRF-032.
- **SC-002**: 2 of 2 planted technical-report ids get their expected status.
- **SC-003**: The existing keys and equivalence tests pass unchanged.

## Assumptions

- The MG-973 assertion map (specs/973-.../evidence/map-test_drift.md) is a gated record and is not edited; this spec
  records the new meaning of DRF-017 and the ids DRF-030 and DRF-031.
- The research-only AC-3 in the ledger notes (research's own matcher) is research's work and out of scope.
