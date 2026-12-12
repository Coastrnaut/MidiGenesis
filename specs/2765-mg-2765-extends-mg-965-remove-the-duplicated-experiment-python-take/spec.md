# Feature Specification: Wording note on MG-965 amendment 003 (studio.py byte-unchanged claim) (MG-2765)

**Feature Branch**: `feat/mg-1083-2739-python-retire`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-2765, extends the passed MG-965 (rule 8; source R8-492, research R-IDEA-32263,
docs/lab/round7/baseline-readiness-note.md note N1). Add a wording note to MG-965: its amendment 003 said
scripts/experiments/studio.py 'stays byte-unchanged before MG-769', but the generated api block changed at fa57165b3
(2026-12-08 19:03 EST) before MG-769 passed (2026-12-10T01:25Z, 539659b55). Test backlog.r8_492.ac01; planted case:
MG-965 reverted to its passed state (no note) makes the test fail."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reviewer reads an accurate MG-965 record (Priority: P1)

A reviewer of the paper's evidence reads MG-965's amendment 003, which says studio.py "stays byte-unchanged before
MG-769". They find, next to it in the ledger and in this feature's folder, a wording note saying that the sentence is
literally untrue: commit fa57165b3 changed studio.py's generated `api` block (optional keyword arguments for
`album add-track`: compile_seed, song; and `auto album`: guard) before MG-769 passed, while the call-and-record runtime
the amendment protects (lines 60-503) did not change.

**Why this priority**: a record that is literally untrue undermines every other statement of the same record.

**Independent Test**: `backlog.r8_492.ac01` passes on the tree.

**Acceptance Scenarios**:

1. **Given** the note file and MG-965's ledger notes, **When** `backlog.r8_492.ac01` runs, **Then** it passes and
   reports the four facts found in both: the amendment 003 sentence, the commit fa57165b3, "api block only" and
   "runtime lines 60-503 unchanged".
2. **Given** MG-965's ledger notes reverted to their passed state (no wording note), **When** the check runs on them,
   **Then** it fails and names the missing fact and the source (ledger).
3. **Given** a note file missing any one of the four facts, **When** the check runs on it, **Then** it fails and names
   that fact and the source (note file).

### Edge Cases

- MG-965's gated `specs/965-*` folder is never edited; the note lives in this feature's folder and in the ledger.
- The note changes no FR or SC id of MG-965, so it is a wording note (cycle-time rule 4), not a reopen or re-gate.
- studio.py changed again after MG-769 (generated api regenerations); the note covers only the claim "before MG-769"
  and says nothing about later regenerations, which the amendment does not cover.

## Clarifications

### Session 2026-12-12

- Q: How does the check decide that a fact is present? → A: by fixed phrases, case-sensitive: "stays byte-unchanged before MG-769", "fa57165b3", "api block only", "lines 60-503 unchanged" (lead default, reversible; plain substring search, no pattern language).
- Q: Which ledger text is read? → A: the MG-965 record in `.autonomy/ledger.json`: its `wording_note.note` (where `mg_ledger wording` writes) or one of its `notes` strings; all four facts must appear in one of them (not split across notes).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature folder MUST hold `mg-965-wording-note.md` stating: the amendment 003 sentence quoted
  exactly ("stays byte-unchanged before MG-769"); the commit fa57165b3 with its date; that the change is the generated
  `api` block only; that the call-and-record runtime (lines 60-503) and every existing call are unchanged; that no FR
  or SC id of MG-965 changes.
- **FR-002**: MG-965's ledger record MUST carry the same note as a wording note (`mg_ledger wording`).
- **FR-003**: CTest `backlog.r8_492.ac01` MUST pass only when both the note file and MG-965's ledger notes carry all
  four facts (sentence, commit, api block only, runtime unchanged).
- **FR-004**: The same test MUST run planted inputs (a ledger note set without the wording note, and one note file per
  missing fact) and pass only when each planted input is rejected with its missing fact and source named.
- **FR-005**: No product code, generated file, experiment script or MG-965 gated spec file changes.

### Key Entities

- **Wording note**: the text of FR-001; one copy in the feature folder, one in MG-965's ledger notes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 facts found in both sources on the tree; the test passes.
- **SC-002**: every planted input (1 reverted ledger state plus 4 single-fact omissions) is rejected with the right
  fact named: 5 of 5.
- **SC-003**: 0 bytes change under `specs/965-*`, `scripts/` and `src/`.

## Assumptions

- The facts were checked against git: `git show fa57165b3` touches studio.py only in two hunks inside `class api`
  (from line 741), and its message names the regen after C57/C58/C59.
- Offline only: no provider call, no spend, no consent or privacy surface (the source's privacy/provider/consent/spend
  tag is carried as a statement that none applies).
- The test reads the ledger JSON as text (the MG-965 record's notes), with no Python.
