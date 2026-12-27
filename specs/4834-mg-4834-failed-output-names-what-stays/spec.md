# Feature Specification: A failed output names what stays

**Feature Branch**: `feat/mg-4802-paid-answers-kept`

**Created**: 2026-12-26

**Status**: Draft

**Input**: MG-4834: "`song create --out` names the draft it stored and never says the song wasn't changed; `chart calibrate --overwrite` names the files already replaced."

## Clarifications

### Session 2026-12-26

Autonomous run: these are the author's defaults, not answers of the owner; each can be changed later.

- Q: When are the places of the output files checked? → A: Before anything is saved, sent or replaced, and once more at the write itself.
- Q: What if a place can no longer be written after the song was made? → A: The song stays; the message names it and the command that writes the files from it.
- Q: Are files that were already written taken back? → A: No. The message names them, because an older file under the same name is gone and can't be brought back.
- Q: Does a continued flow write its files without making the song or asking a provider again? → A: Yes, that is today's behaviour, and the message points to it.
- Q: May both output files have one name? → A: No. It is refused before the start, because the second file would replace the first (judge, 2026-12-26).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song that was made is named when its file fails (Priority: P1)

Someone makes a song and asks for a file of it. The song is made and stored on its draft, but a file can't be written. Today only the file's error comes back. They don't learn that the song exists, and may make it, or pay for it, again.

**Why this priority**: a finished song, perhaps from a paid plan, seems lost.

**Independent Test**: make a song with two files of which the second can't be written, and read the message.

**Acceptance Scenarios**:

1. **Given** the song was made and stored, **When** one of its files can't be written, **Then** the error names the draft, the version, the files already written and the ones not written, and says how to write them from the stored song.
2. **Given** the same with an approval in the same command, **When** the file can't be written, **Then** the error also says that the approval was not recorded.
3. **Given** a command on a song file without a song folder, **When** a file can't be written, **Then** the error says that the song was made on a copy and was not kept.
4. **Given** any of these, **Then** the error nowhere says that the song wasn't changed.
5. **Given** the error of scenario 1 with `--json`, **Then** the error's result holds the draft and the version.
6. **Given** the files are written, **When** the approval can't be stored, **Then** the error names the draft and the version, says that only the approval was not recorded, and the same command with `--resume` approves the song.
7. **Given** the error of scenario 1, **When** the person continues the flow as the message says, **Then** the files are written and hold the stored song.

---

### User Story 2 - A place that can't be written is refused first (Priority: P1)

Someone names an output file in a folder that doesn't exist, or one that is already there, and uses a provider. Today the provider is asked and paid, the song is stored, and only then the place is refused.

**Why this priority**: it avoids a needless payment and a half-finished command.

**Independent Test**: name a place that can't be written and check that nothing was stored or sent.

**Acceptance Scenarios**:

1. **Given** a file of the song can't be written at its place, **When** the command starts, **Then** it is refused with the same reason and exit code as today, nothing is stored and no provider is asked.
2. **Given** a command that ends before the song is made, **Then** its output places play no part, as today.

---

### User Story 3 - A calibration names the files already replaced (Priority: P2)

Someone renews the three files of a calibration over older ones. The first is replaced and the second fails. Today the error names only the failed one, and the folder holds a mix of old and new files that they don't know of.

**Why this priority**: the mix is silent, but the files can be made again.

**Independent Test**: let the second file fail and read the message; name a place where the third can't be written and check that the first stays.

**Acceptance Scenarios**:

1. **Given** the first file was replaced, **When** the second can't be written, **Then** the error names the replaced file and the files not written.
2. **Given** one of the three places can't be written, **When** the command starts, **Then** it is refused and all three older files stay as they were.

### Edge Cases

- No file was written before the failure: the error says so.
- A trial run that writes nothing makes no claim about written files.
- Both files of a song are given the same name, however it is written: refused before the start with `studio.usage.same_output` (exit 2); nothing is stored or sent.
- Another program makes one of the files while the song is being made: that file is refused as already there, and the others are named as written.
- The files are written and the approval can't be stored: the error names the draft and the version, says that only the approval is missing and how to give it.
- A choice for a plan value is refused after the plan was stored: the error says that the plan stays on the draft and no song was made.
- A provider's answer that the song doesn't hold is still shown as today (MG-4205, MG-4363).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Making a song MUST check the places of all its output files before it stores a draft or asks a provider, when the command will write them.
- **FR-002**: When a file of a finished song can't be written, the error MUST name the draft and the version that hold the song, and how to write the files from it.
- **FR-003**: When the song was made on a copy that isn't kept, the error MUST say that instead.
- **FR-004**: When an approval was asked for in the same command and not recorded, the error MUST say so.
- **FR-005**: When one of several files can't be written, the error MUST name the files already written, those of them that replaced an older file, and the files not written.
- **FR-006**: The calibration MUST check all three places before it replaces a file.
- **FR-007**: No error of these two commands after a stored change may say that the song wasn't changed.
- **FR-010**: Two equal places for the files of a song MUST be refused before the start (`studio.usage.same_output`).
- **FR-008**: Existing reason codes, exit codes, the files' bytes and what is sent MUST stay as they are.
- **FR-009**: With machine-readable output, the error result of a finished song MUST hold the draft and the version.

### Key Entities

- **Draft**: the line of versions that belongs to one brief; the finished song is its newest version.
- **Output file**: a copy written at a place the person names.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of the tested failures after a stored song, the message names the draft that holds it.
- **SC-002**: In 0 of the tested refusals of a place was a draft stored, a request sent or a file replaced.
- **SC-003**: In 100% of the tested failures among several files, each file is named as written or not written.
- **SC-004**: With each planted fault a test turns red.

## Assumptions

- The wording is a default for the owner (contracts/texts.md).
- The transcript of a script run is MG-4811; the shared check of a place was made there.
- Exports of other commands keep their own messages.
