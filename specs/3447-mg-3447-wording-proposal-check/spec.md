# Feature Specification: Check of research wording proposals

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-3447)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3447: check of research wording proposals; acceptance AC-1, AC-2 from
.autonomy/ledger.json; extends the MG-3444 check."

## Background

Reviewers propose wording changes to the research claims as entries in review files
(`docs/lab/paper/evidence/literature/review*.json`): the text to replace, the new text and the place. RP-388 section 9
allows a proposal to be applied only when the text to replace is found word for word in the target file. Today people
check this by eye. On main there are 94 such entries and 4 entries that only add text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A proposal is checked before it is applied (Priority: P1) [AC-1, AC-2]

A person is about to apply the proposals of one review file. One command says for each proposal whether its old text is
in the target file, word for word.

**Why this priority**: this is the rule research asked to have checked (ask E4).

**Independent Test**: planted review and target files in CTest `governance.research_records_selftest`.

**Acceptance Scenarios**:

1. **Given** a planted proposal whose old text is in the target, **When** the review file is checked, **Then** it passes.
2. **Given** a planted proposal whose old text is not in the target, **When** the review file is checked, **Then** it
   fails with the review file, the proposal's place and `old text not found in <target file>`.
3. **Given** a planted proposal whose old text occurs twice in the target, **When** the review file is checked, **Then**
   it passes with the note `found 2 times`.

---

### User Story 2 - Malformed proposals do not enter the repository (Priority: P2) [AC-1, AC-2]

Every committed review file is checked for the form of its proposals on each gate.

**Why this priority**: it keeps User Story 1 usable; it finds no wrong wording by itself.

**Independent Test**: CTest `governance.research_proposals` on the repository, and planted files.

**Acceptance Scenarios**:

1. **Given** the review files on main, **When** the check runs, **Then** it passes and prints the number of files and
   proposals.
2. **Given** a planted proposal with an empty new text, the same old and new text, no place, or a place that names no
   existing target file, **When** the check runs, **Then** each fails with its own reason.

### Edge Cases

- A proposal that only adds text has no text to replace: its form is checked, there is nothing to look up.
- A review file without proposals: fine.
- A review file that is not readable JSON: an error.
- A proposal that was applied long ago: its old text is gone, which is right; the gate check therefore does not look for
  old texts in committed files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST find proposals at any depth of a review file: an entry with `replace`, or with `with` and a
  place, where the place is the field `field` or `path`.
- **FR-002**: A proposal MUST have a place and a non-empty new text (`with`); an entry that has `replace` MUST have
  non-empty text there, different from the new text.
- **FR-003**: The target file MUST be taken from the place: `argument-nodes/Cnn.md` when it is named, otherwise the claim
  record of the first claim id in the place, otherwise of the claim id in the review file's name. A proposal without an
  existing target file MUST fail.
- **FR-004**: For every review file, the form (FR-002, FR-003) MUST be checked on each gate and CI run.
- **FR-005**: For a review file given by name, the old text of each proposal MUST also be looked up word for word in the
  target file: in a claim record inside one text value, in an argument node inside the whole text. Not found fails;
  found more than once gives a note with the number.
- **FR-006**: The check MUST change no file and MUST list all failures of a run, each with the review file, the place and
  a plain reason.

### Key Entities

- **Proposal**: place, old text, new text.
- **Target file**: a claim record or an argument node.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All review files on main pass the form check without a change to a research file.
- **SC-002**: 100% of the planted bad proposals fail with their own reason.

## Assumptions

- MG-3444 is implemented first; this is another part of its command.
- Recounting numbers in a new wording stays a written rule for people (RP-388 section 9, ask E4).
- Proposals written as free text in a review cannot be recognised and are not checked.
- Applying a proposal stays manual.
