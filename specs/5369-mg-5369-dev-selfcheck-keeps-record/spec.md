# Feature Specification: A self-check with other programs keeps a registered run's self-check record

**Feature Branch**: `feat/mg-5369-dev-selfcheck-keeps-record` (built on MG-5368)
**Feature id**: MG-5369 (repairs the command `mg_evidence selfcheck`, MG-790 and MG-908)
**Created**: 2026-12-30
**Status**: Draft
**Input**: `mg_evidence selfcheck DIR --dev-bin X` on the folder of a registered run writes its own result over selfcheck.json,
so the registered run's self-check record is lost. Source: MG-5366, Assumptions; reserved by the lead on 2026-12-30.

## Words

- **Run folder**, **registered run**, **development run**: as in MG-5366.
- **Self-check**: the command that checks a run folder. It prints its result as JSON and saves it in the folder.
- **Record**: the file selfcheck.json. It says which programs the check used: registered, development, or none (a check of the
  results only needs no programs).
- **Observation**: the file selfcheck-probe.json, which the check of the programs writes beside the record.

## Clarifications

### Session 2026-12-30 (nobody was asked: recorded defaults, each reversible)

- Q: Refuse such a check, or do it without saving? → A: Do it without saving. Looking at a registered folder with other programs
  is useful and harmless; only the overwriting is wrong.
- Q: The order names development programs. What about a check of the results only, without any programs? → A: The same.
  It loses the same record: the checks of the programs and the word "registered".
- Q: What if the record can't be read, or doesn't say which programs it used? → A: It is kept too, as in MG-5366: it may be a
  registered run's.
- Q: And the observation? → A: It belongs to the record. When the record is kept, so is the observation; otherwise each is written as before.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The registered record stays (Priority: P1)

Someone looks at the folder of a finished registered run with the self-check, but with development programs or without any. They
read the result, and the run's own record is still there afterwards.

**Why this priority**: the record is part of the evidence. The bundle holds it, and it can't be made again as it was.

**Independent Test**: a made-up run folder with a registered record; run each kind of self-check; compare all files before and after.

**Acceptance Scenarios**:

1. **Given** a run folder whose record says registered, **When** the self-check runs with development programs, **Then** its result
   is printed as before, with the same exit code, every file of the folder is unchanged with none added, and a note says so.
2. **Given** the same folder, **When** only the results are checked, without programs, **Then** the outcome is the same.
3. **Given** a folder whose record can't be read or doesn't say which programs it used, **When** either check runs, **Then** the outcome is
   the same, and the note gives this as the reason.

---

### User Story 2 - Every other self-check saves its result as before (Priority: P1)

**Why this priority**: runs and their tests depend on the saved result.

**Independent Test**: the same folder without a record, and with a record of each other kind.

**Acceptance Scenarios**:

1. **Given** a run folder without a record, or with one that says development or none, **When** the self-check runs with
   development programs or without any, **Then** the record holds the printed result and there is no note.
2. **Given** a folder with a registered record, **When** the self-check runs with registered programs, **Then** the record holds the
   printed result, as before.

### Edge Cases

- **A stopped registered run without a record yet**: the check saves its result as before. Nothing is lost: the run writes both
  files again when it is resumed. As today, a check with another project folder may leave another fingerprint of the fixture list there;
  the resumed run then fails that check until the file is removed.
- **The run itself**: a run of all entries writes its record as before; this is only about the separate command.
- **A record lost earlier**: it says development now and can't be told from a real one. It isn't brought back.
- **Usage errors, missing folder**: today's answers and exit codes stay.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A self-check without registered programs MUST NOT create, change or remove any file in a run folder whose record
  says registered.
- **FR-002**: The same MUST hold when there is a record that can't be read or that says none of the three kinds.
- **FR-003**: In both cases the check MUST still run, print the same result and end with the same exit code as when it saves.
- **FR-004**: In both cases a note on the error output MUST say that nothing in the folder was changed, why, and that the
  result is only printed.
- **FR-005**: In every other case the record and the observation MUST be written as before, without a note.
- **FR-006**: A run of all entries MUST write its record as before.

### Key Entities

- **Record** and **observation**: see Words.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every made-up folder of story 1, 100% of the files have the same bytes after the check, and none is added.
- **SC-002**: In every made-up folder of story 2 the record equals the printed result.
- **SC-003**: Every existing test of the self-check and of the runs passes unchanged.

## Assumptions

- A self-check with registered programs may still replace a registered record, also with a check of one part only. That is
  today's behaviour and not part of this order.
- The note is a text that a person sees: the owner approves its wording.
- The test starts no Python, but CMake registers it only where it finds Python, and making the root needs git. Without Python it
  is missing without a word; so a log counts only when it shows its name.
- Nothing here sends anything to a provider, and no key is read.
