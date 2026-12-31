# Feature Specification: One login, one usage record

**Feature Branch**: `feat/mg-4858-4853-guards-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4944 (MONEY, VALUE 4): "The usage state's login key is made from the real folder, not from its raw text: C:/x/login and C:\x\login\ get one file, so a stop under one spelling holds under the other."

**The gap in this version** (read in the code at 5508c5587e): Claude Code keeps a login in a settings folder, and the program keeps one usage record for each such folder. The record's
name comes from the text of the folder's path. The same folder written in another way gets a record of its own, so a stop, an extra-usage hold or a refused limit noted under
one spelling does not hold under the other, and paid sends go on.

**Words**: *login* = a Claude Code settings folder. *Spelling* = the text the folder is given with (the variable `CLAUDE_CONFIG_DIR`). *Usage record*, *hold*, *refused limit*, *reading* and
*earlier version's place* as in MG-4858.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Which path counts when the folder is a link? → A: The folder it leads to, because the sign-in lies there.
- Q: Does the default folder named outright count as the default login? → A: Yes on Windows and Linux; on macOS it stays a login of its own (see Assumptions).
- Q: What if two spellings already have records of their own? → A: Both are taken over; of each value the stricter counts.
- Q: Are records of spellings that can't be known looked for? → A: No. The name of a record is a hash that gives no path away; the limit is stated.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hold counts under every spelling (Priority: P1)

A person starts the studio from one place and a batch from another. Both use the same settings folder, written differently. What holds one holds the other.

**Why this priority**: otherwise the second program sends although the login is held because further sends could cost money.

**Independent Test**: record a hold with one spelling, ask with another: the same refusal.

**Acceptance Scenarios**:

1. **Given** a hold noted under one spelling, **When** a send is asked for under another spelling of the same folder (other slashes, a slash at the end, `.` or `..` in it, on Windows other letter case, a link to it), **Then** it is refused with the same message and nothing starts.
2. **Given** the stop that only a person clears, **When** the person clears it under one spelling, **Then** it is cleared under every spelling.
3. **Given** two different folders, **Then** a hold of one never holds the other, and a reading of one never ends a hold of the other.
4. **Given** the default folder named outright, **Then** it is the same login as with no folder named (Windows and Linux).

### User Story 2 - Holds already stored under a spelling are kept (Priority: P1)

**Why this priority**: otherwise the update itself would lose them.

**Independent Test**: plant a hold in the record an earlier version made for the spelling in use; start the new version: held.

**Acceptance Scenarios**:

1. **Given** a record that an earlier version stored under the spelling in use now, or under the same text with other slashes, with or without the slash at the end, **When** the new version looks at the holds, **Then** it is taken over once by the rules of MG-4858 (the stricter value counts, the old file stays as it is).
2. **Given** several such records, **Then** the strictest value of all counts.
3. **Given** a stop taken over and then cleared by a person, **Then** the unchanged old record does not bring it back.
4. **Given** such an old record that cannot be read, **Then** nothing is sent and the message names the file.
5. **Given** a record of the login that is gone and a note that the login was used, stored under a spelling in use now, **Then** the usage is read before the next send.

### User paths

```
PATH      command: midigenesis_ws factory run ... --fake-claude FAKE, CLAUDE_CONFIG_DIR written with other slashes than at the time of the hold
INPUT     typed figures; an extra-usage hold of the login
SEES      exit 5; cli.usage.extra_usage and the hold's end time
STORED    one usage record for the login
KILL      run again: still exit 5, no start
NOT       no hold: the songs are sent
TEST      cli.factory_hold_before_start (extended)
```

### Edge Cases

- The folder does not exist yet, or its drive is not there: the cleaned path counts. When the folder exists later and is a link, the record made under the path is taken over.
- A folder name with letters outside ASCII is one login in every spelling, and its record keeps its content.
- An empty value of the variable means the default folder, as before.
- An old record made with other letter case than both the text in use and the folder's own name cannot be found: its name gives no path away. This is a stated limit.
- A path that is not absolute: a batch refuses it, as today (MG-3911); the studio reads it from its current folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The usage record, its notes, its used mark and the login shown in the usage log MUST belong to the real settings folder: every spelling of one folder MUST give the same record, in the studio, the command line and the factory.
- **FR-002**: Different folders MUST have different records.
- **FR-003**: Records under the names that earlier versions gave MUST be looked for and taken over by MG-4858's rules (once, the stricter counts, never changed, unreadable refuses): for the text in use, its forms with other slashes and with or without the slash at the end, and the folder's real path, in the earlier version's place and in the user's own folder.
- **FR-004**: A used mark under one of those names MUST count as a sign of earlier calls.
- **FR-005**: The record of the default folder MUST keep its name, so that nothing is taken over for a person who never named a folder.
- **FR-006**: The record, its name and the log MUST NOT show the path, only its hash, as today.

### Key Entities

- **Login**: the real settings folder; its hash names the record.
- **Earlier name**: the hash of one spelling; only read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a hold noted under one of 5 spellings, 0 sends start under each of the other 4.
- **SC-002**: Each kind of hold stored under an earlier name (extra usage, stop, refused limit) holds after the update.
- **SC-003**: Two folders never share a record.

## Assumptions

- It builds on MG-4858 and joins with it or after it.
- The approval of a batch keeps its own comparison (MG-3911): other slashes are the same folder there, other letter case or a link asks for the approval again. That is stricter and stays.
- On macOS the default folder named outright stays a login of its own: whether Claude Code uses the same sign-in for both is not known here.
