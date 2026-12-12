# Feature Specification: Research ledger schema check

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-3444)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3444: read-only schema check of the research ledger; acceptance AC-1, AC-2 from
.autonomy/ledger.json; the ledger path is one constant or option."

## Background

The research ledger `docs/lab/paper/ledger.json` lists 771 research items (`RP-NNN`). It is edited by hand and no tool
reads it, so a repeated id, a wrong status word or a link to an item that does not exist goes unnoticed. Research wrote
the schema down in `docs/lab/paper/rules/RP-723-ledger-schema.md` (on `research/paper`, not yet on main). The file will
later move to `.autonomy/research-ledger.json`.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: Does a field the schema does not name fail the check? → A: No, it is printed as a note. A wrong name for a required
  field fails anyway as a missing field, and research can add a field without waiting for a tool change. (Research
  proposed a failure, check C4. Its field table has `outcome` since 2026-12-12, so that field gives no note.)
- Q: Does a done item without evidence fail? → A: No; about 130 old items would fail today and AC-2 asks the current file
  to pass. Research owns that clean-up (RP-723 rule W1).
- Q: What if a parent field names several items? → A: The ids are split at `|` and each must exist.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A broken research ledger is caught before it is merged (Priority: P1) [AC-1, AC-2]

A person edits the research ledger and runs the repository checks. A mistake in the file's shape fails one named check
that says which item and which field is wrong.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `governance.research_ledger_schema` on the current file and
`governance.research_records_selftest` on planted copies.

**Acceptance Scenarios**:

1. **Given** the ledger on main, **When** the check runs, **Then** it passes and prints the number of items and the count
   per status.
2. **Given** a planted copy in which one id occurs twice, **When** the check runs, **Then** it fails with
   `duplicate id RP-NNN`.
3. **Given** a planted copy in which an item's parent is `RP-9999` and no such item exists, **When** the check runs,
   **Then** it fails with the item's id and `parent RP-9999 does not exist`.
4. **Given** a planted copy with status `blocked`, **When** the check runs, **Then** it fails with the item's id and
   `unknown status "blocked"`.
5. **Given** a planted copy in which one item has no `acceptance`, **When** the check runs, **Then** it fails with the
   item's id and `missing field acceptance`.
6. **Given** the ledger has moved, **When** the new path is given, **Then** the same check runs on it without any other
   change.

### Edge Cases

- The file is missing or is not readable JSON: a clear error, not a pass.
- A parent field with several ids joined by `|` (4 items today): every id is looked up.
- A parent chain that leads back to the item itself: reported.
- A field the schema does not name: reported as a note; it does not fail.
- Several mistakes: all are listed in one run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST only read the ledger; it MUST change no file.
- **FR-002**: The ledger path MUST be written in one place and MUST be replaceable by an option.
- **FR-003**: The check MUST fail when the top level lacks `schema`, `scope`, `baseline`, `current`, `next_action`,
  `features` or `history`, when `schema` is not `midigenesis.paper.ledger.v1`, or when the item list is empty.
  `current` may be null.
- **FR-004**: Every item MUST have `id`, `title`, `acceptance`, `status` as non-empty text and `evidence` as a list of
  texts; anything else fails and names the item and the field.
- **FR-005**: Every id MUST be `RP-` followed by at least three digits and MUST occur once.
- **FR-006**: Every status MUST be `pending`, `in_progress`, `done` or `superseded`.
- **FR-007**: Every id named in `parent` MUST exist and MUST NOT lead back to the item.
- **FR-008**: A `superseded` item MUST have a non-empty `superseded_by` text.
- **FR-009**: All failures of one run MUST be listed, each with the item's id and a plain reason.
- **FR-010**: A field the schema does not name MUST be printed as a note with the number of items that have it, and MUST NOT
  fail the check.
- **FR-011**: The check MUST run as a governance test on every gate and CI run, and its planted copies as a second test.

### Key Entities

- **Research ledger**: top-level fields and a list of items.
- **Research item**: id, title, acceptance, status, evidence; optional parent and superseded_by.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The current ledger passes with 0 failures.
- **SC-002**: Each planted mistake of the acceptance scenarios and of FR-003, FR-007 and FR-008 fails with its own
  reason; 100% are caught.
- **SC-003**: The check of the current file ends in under 10 seconds.

## Assumptions

- The schema version in force is v1; the proposed v2 fields are not checked.
- Not checked here: whether evidence paths exist, titles, open progress text and finding locators (checks C5, C6, C8,
  C9 of the research rules). About 130 old done items break C5 today.
- The source-note, register and proposal checks are MG-3445, MG-3446 and MG-3447.
