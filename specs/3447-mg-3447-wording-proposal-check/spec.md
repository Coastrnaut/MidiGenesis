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

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: Does the gate check look for old texts in the 94 committed proposals? → A: No. 18 of them no longer find theirs
  because they were applied or the text was reworded since. Only a review file given by name is checked for its texts.
- Q: Ask E4 says "at the given commit"; which version of the target is read? → A: The files as checked out. A person who
  needs another commit checks it out first; the check starts no other program.
- Q: Does a missing old text fail when the new text is already there? → A: It fails, with the added words "the new text is
  already there", so the person sees that the proposal was applied.
- Q: What about an entry that only adds text? → A: Accepted when it has a place and a text; there is nothing to look up.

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
3. **Given** a planted proposal with `repalce` instead of `replace`, **When** the check runs, **Then** it fails with
   `unknown field "repalce"`.
4. **Given** planted review files without any proposal, **When** the check runs, **Then** it stops with an error and says
   that nothing was checked.

### Edge Cases

- A proposal that only adds text has no text to replace: its form is checked, there is nothing to look up.
- A review file without proposals: fine on the gate as long as another one has some; an error when that file was given
  by name, because nothing was checked.
- A review file that is not readable JSON: an error.
- A proposal that was applied long ago: its old text is gone, which is right; the gate check therefore does not look for
  old texts in committed files.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST find proposals at any depth of a review file: every entry with `replace` or `with`. The place
  of a proposal is its field `field` or `path`.
- **FR-002**: A proposal MUST have a place and a non-empty new text (`with`); an entry that has `replace` MUST have
  non-empty text there, different from the new text. Other fields than `field`, `path`, `id`, `issue`, `also`, `replace`
  and `with` MUST fail, because an unknown field may be a misspelled `replace` whose old text would go unchecked.
- **FR-003**: The target file MUST be taken from the place: `argument-nodes/Cnn.md` when it is named, otherwise the claim
  record of the first claim id in the place, otherwise of the claim id in the review file's name. A proposal without an
  existing target file MUST fail.
- **FR-004**: For every review file, the form (FR-002, FR-003) MUST be checked on each gate and CI run. A folder that
  cannot be listed, and review files that hold no proposal at all, MUST be an error: then nothing was checked.
- **FR-005**: For a review file given by name, the old text of each proposal MUST also be looked up word for word in the
  target file: in a claim record inside one text value, in an argument node inside the whole text. Not found fails,
  and the reason says when the new text is already there; found more than once gives a note with the number.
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
- Proposals written as free text in a review cannot be recognised and are not checked. The same holds for an entry in
  which both `replace` and `with` are misspelled or have other names (`old`/`new`, `from`/`to`, `proposed`).
- Applying a proposal stays manual.
