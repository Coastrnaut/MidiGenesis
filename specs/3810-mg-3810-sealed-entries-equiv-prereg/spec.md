# Feature Specification: Sealed entries are refused by equiv run and by a prereg that points at them (MG-3810)

**Feature Branch**: `feat/g-lab-4` (spec folder `specs/3810-mg-3810-sealed-entries-equiv-prereg`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3810. Sealed entries (E43, E63) are refused by `mg_evidence equiv run` and by
`mg_evidence run --entry <prereg file>` when the prereg names one as its entry or points to its analysis script; exit 7
`evidence.refused.sealed`, nothing started, nothing written; other preregs still run. Planted roots only."

Source: ledger MG-3810, with research's ruling of 2026-12-21 (A and C, narrow). Predecessor: MG-2084, which has passed;
its amendment 001 lists these two paths as known limits. That folder is not edited.

## Clarifications

### Session 2026-12-21

Autonomous run: each question was answered with the recommended default, recorded as a reversible agent decision within
research's narrow ruling.

- Q: When does a prereg name a sealed entry "as its entry"? → A: When the experiment's name (its folder or the title of
  `prereg.md`) holds the id as a whole word, when a field of `prereg.md` whose label begins with "Entry" holds it, when
  a heading of `prereg.md` begins with the id, or when `run.py` holds the id as a quoted value of its own or as the
  value in a quoted `--entry=<id>`. A mention in a sentence or a comment does not count, so a prereg may say that it
  differs from E43.
- Q: When does a file "point to" the analysis script? → A: When it holds the entry's own folder below an `experiments`
  folder or package, the path `<id>/analysis`, or the entry's own module `entries/<id>.`; letter case and the slash
  form do not matter. The whole folder counts, not only `analysis.py`, because every file in it belongs to the entry.
- Q: When does an extra runner argument name a sealed entry? → A: When it holds the id as a whole word, in any letter
  case; a path to its script holds the id too. An argument has no prose, so nothing finer is needed.
- Q: Which ids count? → A: The ids the MG-2084 guard holds sealed for the root in use: E43 and E63 always, those of the
  dated list, and entries recorded `not_run` with `holdout_sealed`. An id in a later list is covered without a change.
- Q: Where does the guard stand among the other refusals? → A: For a prereg, right after the path is accepted and before
  the lock is read, so a sealed prereg is refused as sealed whatever its lock says. For `equiv run`, after the checks of
  the arguments and before the first folder or process; an argument that breaks an older rule keeps its older code.
- Q: Do the commands get options for the guard? → A: `equiv run` gets none. `run` already has the two of MG-2084; a
  prereg uses them in the same way, and they can only add ids.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An equivalence run never starts a sealed entry (Priority: P1)

An engineer compares an old revision with the current one by `mg_evidence equiv run --entry Exx`. The old side runs the
scripts of the old revision, which know nothing about sealed entries. When the entry is sealed, the command stops before
either side starts.

**Why this priority**: the old side is the one path in the program that runs code older than the guard, so nothing
further down would stop it.

**Independent Test**: a planted repository whose stand-in runner writes a marker file; `equiv run --entry E43` is
refused, the marker does not exist and neither does the output folder.

**Acceptance Scenarios**:

1. **Given** a planted repository with a stand-in runner, **When** `equiv run` names E43, E63 or an id that only the
   sealed list holds, **Then** it exits 7 with `evidence.refused.sealed`, no side starts and no folder appears.
2. **Given** the same repository, **When** the entry is unsealed but an extra runner argument names a sealed entry,
   **Then** it is refused in the same way.
3. **Given** the same repository, **When** `equiv run` names an unsealed entry, **Then** both sides run as before.

### User Story 2 - A prereg cannot stand in for a sealed entry (Priority: P1)

An operator runs a frozen experiment by its prereg file. When that prereg names a sealed entry as its entry, the command
stops before anything starts.

**Why this priority**: the prereg path starts its own program without passing the guard for entry ids.

**Independent Test**: a planted, correctly frozen prereg that names E43 as its entry and whose program writes a marker.

**Acceptance Scenarios**:

1. **Given** a frozen planted prereg that names E43 or E63 as its entry, **When** it is run, **Then** exit 7
   `evidence.refused.sealed`, its program does not start and no result is written.
2. **Given** a frozen planted prereg that only mentions E43 in a sentence, **When** it is run, **Then** it runs.

### User Story 3 - A prereg cannot start a sealed entry's analysis (Priority: P1)

The same, for a prereg that does not name the entry but points to its analysis script.

**Why this priority**: it is the same opening by another name.

**Independent Test**: a planted, frozen prereg whose files point to the analysis script of E43 or E63.

**Acceptance Scenarios**:

1. **Given** a frozen planted prereg whose text, program or fixture list points to the analysis script of E43 or E63,
   **When** it is run, **Then** exit 7 `evidence.refused.sealed`, nothing starts and nothing is written.
2. **Given** a frozen planted prereg that points to the analysis script of an unsealed entry, **When** it is run,
   **Then** it runs.

### Edge Cases

- The id in lower case (`e43`): refused.
- An id that only contains the digits (`E430`, `E143`): not refused.
- A path with backslashes, or in other letter case: refused.
- A sealed prereg that is also not frozen, or changed after its freeze: refused as sealed; the guard comes first.
- The sealed list is missing or damaged: both commands refuse with `evidence.refused.sealed_list`, as MG-2084 does.
- A program that builds the path from pieces, or starts another file which does: not detected; stated under Assumptions.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence equiv run` MUST pass its entry id through the sealed guard of MG-2084 (sealed list, status
  records and the two ids that are always sealed) of the current tree, before either side starts and before anything is
  written.
- **FR-002**: `mg_evidence equiv run` MUST refuse an extra runner argument that names a sealed entry or points to its
  analysis script, in the same way.
- **FR-003**: `mg_evidence run` with a prereg file MUST refuse when the prereg names a sealed entry as its entry, before
  its program starts and before anything is written.
- **FR-004**: `mg_evidence run` with a prereg file MUST refuse when `prereg.md`, `run.py` or `fixtures.json` points to
  the analysis script of a sealed entry, at the same place.
- **FR-005**: Each refusal MUST be exit 7 with code `evidence.refused.sealed` and name the sealed ids and the kind of
  file, without any holdout path. The guard opens nothing under a holdout folder.
- **FR-006**: A prereg that neither names a sealed entry as its entry nor points to its analysis script MUST still run,
  with unchanged output; so MUST an equivalence run of an unsealed entry.
- **FR-007**: The guard MUST fail closed: without a readable sealed list both commands refuse. No option of either
  command may turn the guard off or remove an id from it.
- **FR-008**: Paid entries are outside this feature: neither command refuses for spend.

### Key Entities

- **Sealed entry**: an entry id that the MG-2084 guard holds sealed (E43 and E63 always).
- **Prereg**: a frozen experiment folder: its text, its program and its fixture list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For both sealed ids, 100% of the planted attempts by either command are refused with exit 7, with 0
  programs started and 0 files written (tests `evidence.sealed_equiv_run_refused`, `evidence.sealed_prereg_entry_refused`,
  `evidence.sealed_prereg_script_refused`).
- **SC-002**: Every unrelated planted prereg and the unsealed planted equivalence run still complete.
- **SC-003**: The existing tests of both commands pass; the only change to them is that their planted roots hold the
  sealed list.

## Assumptions

- The other known limits listed in MG-2084 amendment 001 stay as they are.
- The guard reads names and paths as written. It is a guard against a mistake, not against a program written to hide
  what it starts. The frozen files are reviewed before the freeze.
- No test runs E43 or E63 on real inputs, and none names another sealed list.
