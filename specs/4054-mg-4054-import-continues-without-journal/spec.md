# Feature Specification: A project import goes on when its journal holds no complete snapshot

**Feature Branch**: `fix/recheck-import-1`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4054 (dependency MG-333, specs/333-mg-333-legacy-import User Story 4 scenario 3, gated and not edited;
re-check report MG-333 G1). `midigenesis_ws import song.mgproj --into new --journal recovery.mgj`, where the journal holds
only a torn record, ends with exit 5 and imports nothing. MG-333 promised: "the report says so and only the project is
imported; alone, it is refused and nothing is created".

## Clarifications

### Session 2026-12-22

- Q: How does the warning name the journal: by the path typed or by the file name? → A: By the file name (as the import
  report names the project, "old.mgproj"), so the report does not depend on the folder (recommended).
- Q: Does a project import with an empty journal end with a special exit code? → A: No; it ends 0 like any import with
  warnings, and the warning is the signal (recommended: exit codes stay those of MG-333).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The project is imported and the report names the empty journal (Priority: P1)

After a crash of the old studio a musician imports their project together with the recovery journal found beside it. The
journal was cut off before it held one whole snapshot. Today the whole import is refused, so the good project is not
imported either.

**Why this priority**: it is the promise of MG-333 and blocks a migration for no gain; no work is in the journal to lose.

**Independent Test**: through the real `midigenesis_ws import` command, import a project with a torn journal: the command
ends 0, the workspace holds the project, there is no `recovered-journal` branch, and one warning names the journal.

**Acceptance Scenarios**:

1. **Given** a valid project and a journal holding only a torn record, **When** `midigenesis_ws import song.mgproj --into
   new --journal recovery.mgj` runs, **Then** it ends 0, main holds the project as its next version, there is no
   `recovered-journal` branch, and the report has exactly one warning that names `recovery.mgj` and says "the journal holds
   no complete snapshot; only the project was imported".
2. **Given** the same with `--json`, **When** it runs, **Then** `ok` is true, `recovered` is null and `warnings` holds that
   one journal warning.
3. **Given** a valid project and a journal with a complete snapshot, **When** imported, **Then** the import works as today
   (main holds the project, `recovered-journal` holds the snapshot).

---

### User Story 2 - A journal alone still has to hold a snapshot (Priority: P2)

**Why this priority**: with no project there is nothing to import, so the refusal stays.

**Independent Test**: import the torn journal alone: exit 5, the target folder does not exist afterwards.

**Acceptance Scenarios**:

1. **Given** only the torn journal, **When** `midigenesis_ws import --into new --journal recovery.mgj` runs, **Then** it
   ends 5 with `ws.import.journal` and the folder `new` does not exist.
2. **Given** a project and a journal path that cannot be read (missing file), **When** imported, **Then** the import is
   refused as today and nothing is created.

### Edge Cases

- An empty journal file (0 bytes) beside a project: treated as holding no complete snapshot (User Story 1).
- A journal with a damaged record in the middle: out of scope here (re-check G2, MG-3913).
- The warning appears once, after the project's own warnings, in both the text and `--json` reports.
- The journal file and the project file are not changed by the import.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a project (or other primary source) is given and the journal holds no complete snapshot, the import
  MUST go on with the project alone, end 0, and add one warning: "<journal file name>: the journal holds no complete
  snapshot; only the project was imported" (the file name without its folder, for example "recovery.mgj").
- **FR-002**: In that case no `recovered-journal` branch is made; the report's recovered entry is empty.
- **FR-003**: A journal given without a primary source that holds no complete snapshot MUST still be refused with exit 5
  (`ws.import.journal`), and the target folder MUST not be left behind.
- **FR-004**: A journal file that cannot be read (missing, unreadable) MUST still refuse the import as today, with or
  without a project.
- **FR-005**: An import with a journal that holds a complete snapshot MUST behave as today.
- **FR-006**: The check runs offline with no provider and includes one test through the `midigenesis_ws import` command
  line with the planted fault `journal-blocks-project` (the old result, exit 5 for project plus torn journal) refused by
  the check.

### Key Entities

- **Journal warning**: one report line naming the journal file and saying only the project was imported.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Project plus torn journal: exit 0, 1 journal warning, 0 `recovered-journal` branches, main has 2 versions
  (the initial one and the project).
- **SC-002**: Torn journal alone: exit 5, the target folder absent (1 of 1).
- **SC-003**: Project plus a complete journal: today's MG-333 command-line test (importProjectAndJournal in the
  workspace command-line tests) passes unchanged (1 of 1).
- **SC-004**: The planted fault `journal-blocks-project` is refused by the check (1 of 1).

## Assumptions

- "Holds no complete snapshot" is the journal reader's existing verdict (`ws.import.journal`); this feature does not
  change how a journal is read.
- The exit code table of MG-333 (5: journal without a complete snapshot) now applies to a journal alone; MG-333's gated
  folder is not edited, and the rule is stated in this feature's contract and the command reference.
- The person reaches this through `midigenesis_ws import`; that is the user's way tested.
