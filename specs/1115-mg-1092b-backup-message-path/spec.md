# Feature Specification: Project save backup refusal names the file (MG-1092b)

**Feature Branch**: `round8/mg-1062b-1092b`

**Created**: 2026-12-10

**Status**: Draft

**Input**: User description: "MG-1092b: follow-up to MG-1092 finding F08 / fault map gap row F40-19. When a project save fails at the backup step (for example the target path is an existing folder), the refusal replaces the shared writer's message with 'cannot create backup; original preserved', which names no file. The refusal must name the target path in the same form as the other refusal of the same save; the reliability test turns its printed FINDING into an assertion; fault map row F40-19 becomes covered."

## Clarifications

### Session 2026-12-10

- Q: Should the path in the backup refusal be shortened or redacted (for example the file name only)? → A: No: the full path exactly as the caller gave it, the same form as the `io.open` refusal of the same save (lead default; local-only message, no telemetry).
- Q: Should the `io.write` message of the same save ("write failed; original preserved") also gain the path in this feature? → A: No: only the `io.backup` message changes (the F40-19 finding); other messages stay byte-identical (FR-003); a wider message review would be its own id.
- Q: Where is the closure of MG-1092's finding 1 recorded? → A: In this feature's own evidence (`evidence/findings-closure.md`) and in the fault map row; MG-1092's spec folder is not edited (its record stays as gated).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The backup refusal tells the person which file failed (Priority: P1)

A person saves a song project (studio, CLI or an agent through the workspace) to a path where the save cannot make
its backup copy, for example because the path is an existing folder. Today the error reads "cannot create backup;
original preserved" and does not say which file was meant, so with several projects or exports open the person cannot
tell which save failed. After this change the error names the path the person asked to save to.

**Why this priority**: It is the whole feature: MG-1092's fault map lists it as the only open gap of the write-failure
area (F40-19).

**Independent Test**: Save a project over an existing folder; the refusal keeps the code `io.backup`, its message
contains the target path, and the folder and its contents are unchanged.

**Acceptance Scenarios**:

1. **Given** a target path that is an existing folder holding a file, **When** a project save to that path is
   attempted, **Then** the save is refused with code `io.backup`, the message is
   `cannot create backup of '<path>'; original preserved` with `<path>` the path as given, the folder and its file are
   unchanged and no temporary file is left beside it.
2. **Given** the same refusal, **When** the reliability test `core.r8_reliability_write_real` runs, **Then** it
   asserts that the message names the path (it no longer prints a `FINDING` line for this case) and passes.
3. **Given** the fault map `tests/reliability/fault-map.tsv`, **When** the map check `governance.r8_fault_map` runs,
   **Then** row F40-19 is `covered` by `core.r8_reliability_write_real` with an empty reason and the check passes.

### Edge Cases

- A target path with non-ASCII characters: the path is placed in the message as the same UTF-8 text the caller gave
  (the existing `io.open` message of the same save does the same).
- A save without a backup requested never reaches the backup step; nothing changes for it.
- The other refusals of the same save (`io.open`, `io.write`, `io.rename`) keep their current codes and messages;
  only the `io.backup` message changes.
- A successful save is byte-identical to before (the change touches only the failure message).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A project save that fails at the backup step MUST report code `io.backup` with the message
  `cannot create backup of '<path>'; original preserved`, where `<path>` is the target path exactly as the caller
  passed it (the same form the `io.open` refusal of the same save uses). No new error code is introduced.
- **FR-002**: On that refusal the original file (or folder) at the target MUST be unchanged and no temporary file MUST
  remain (existing behaviour, re-asserted).
- **FR-003**: No other refusal code or message of the save, and no successful save output, MUST change.
- **FR-004**: The reliability test `core.r8_reliability_write_real` MUST assert that every refusal message it checks
  names the target path, including project save over a folder; the special case that printed
  `FINDING write_message ...` MUST be removed.
- **FR-005**: Fault map row F40-19 MUST read `covered`, list `core.r8_reliability_write_real` as its test and carry no
  gap reason; `governance.r8_fault_map` MUST pass with it.
- **FR-006**: The closure of MG-1092's finding 1 MUST be recorded in this feature's `evidence/findings-closure.md`
  (finding, old and new message, test that now asserts it, fault map row); MG-1092's spec folder is not edited.
- **FR-007**: The build and the targeted test runs (feature tests, `^(governance|docs)\.` and the touched reliability
  and save areas) MUST be recorded with their results in this feature's `evidence/targeted-tests.md`.

### Key Entities

- **Save refusal**: a typed error (code, message) returned to the caller of a project save.
- **Fault map row F40-19**: the reliability map entry for "project save over a folder" (id, fault, component,
  acceptance, tests, status, reason, review).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 4 of 4 real write failures checked by the reliability test (project save and MIDI write, parent is a
  file and target is a folder) give a message that contains the target path; 0 `FINDING` lines are printed.
- **SC-002**: The fault map has 0 `gap` rows in the write-failure area after the change (F40-19 covered).
- **SC-003**: The existing save tests of the project file and of the shared writer pass unchanged.

## Assumptions

- Paths appear in refusal messages unredacted: the `io.open` and `io.rename` messages of the same function and the
  shared writer's own messages already include the full path, and these messages are shown only to the local person
  who chose the path (no telemetry; the workspace's redacted logs are out of scope).
- "Project save" here is every caller of the project file writer's text save with a backup; all callers get the
  improved message.
- The Qt-free core rule holds (the change is in the Qt-free core).
- No ledger change on main; MG-1092b is recorded only on the Round 8 branch per the 2026-12-09 rules.
