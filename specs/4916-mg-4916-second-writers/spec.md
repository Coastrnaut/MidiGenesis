# Feature Specification: Shared run files keep every line when two programs write

**Feature Branch**: `feat/mg-4916-second-writers`
**Created**: 2026-12-25
**Status**: Draft
**Input**: MG-4916. Four files of a person can have a second writer: the event log of a batch run, the progress list of an interleaved batch, the selection of an older result folder in the experiment monitor, and the key file. Two programs that write at the same moment can lose what one of them wrote.

## Clarifications

### Session 2026-12-25

The build agent took these defaults in an autonomous run. Each can be changed later.

- Q: What happens to a stall entry when another program holds the log? → A: It is left out this time, because "one entry per stall" can only be checked in turn. The watching person is told about the stall as today, and the next watch that looks adds the entry.
- Q: What happens when a program ends while it holds a file? → A: Its turn is free at once. The next program goes on.
- Q: What does a person read when going back is refused? → A: Today's sentence when the selection has changed. A new sentence, "another program is using this selection; nothing changed, so try again", when it is held.
- Q: What if an entry can't be added at all? → A: The batch goes on. For the progress list the person gets one line that names the position. For the event log it stays as today: the caller learns it.

### Session 2026-12-31 (taken over to today's main)

- Q: What of this is on main already? → A: The stop before a send whose start line can't be written (FR-015, SC-006): MG-4707 brought it, with the code `factory.event_unsaved`, its own words and `core.factory_drills` as its test. Since MG-5245 an entry of the event log waits for a file that another program holds open; that stays. Everything else is still missing: the event log and the progress list are written in two steps, going back and saving an account take no turn.
- Q: How long does the window stand still? → A: At most 2 seconds for the turn and the journal together, and 2 seconds for the key file. Ruling 368 sets this for every step in the window's own thread; the earlier 5 seconds are gone.
- Q: What does a stall entry in a new log do when the earlier log is lost? → A: The log begins with the line that says so (ruling 349), in the same write.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The log of a batch is complete (Priority: P1)

A person runs a batch and watches it from a second program. Later they read the event log to see what happened to each song.

**Why this priority**: The log is what a person reads after a stop or a stall. A missing line hides what happened, for example that a request may have gone out.

**Independent Test**: Let several programs add entries to one event log at the same moment and count the entries.

**Acceptance Scenarios**:

1. **Given** a batch run and a second program that adds entries to the same log, **When** both write at the same moment, **Then** every entry of both is in the log, whole and on a line of its own.
2. **Given** a log whose last line was cut off, **When** the next entry is added, **Then** the cut-off text stays as it is and the new entry starts on a new line.
3. **Given** a batch that has stalled and two programs that watch it, **When** both notice the stall at the same moment, **Then** the log has one stall entry for that stall.
4. **Given** an interleaved batch folder that two programs write to, **When** both add a line to its progress list, **Then** both lines are there, whole.
5. **Given** another program that holds the log and does not let go, **When** the batch adds an entry, **Then** the entry is in the log after a short, bounded wait and the batch goes on.

### User Story 2 - Going back to an earlier selection counts once (Priority: P2)

A person has the experiment monitor open in two windows on one result folder and goes back to the earlier selection in both.

**Why this priority**: Both windows say that it worked, but only one step was made. The person then trusts a selection that is not the one they think.

**Independent Test**: Let two programs go back from the same selection at the same moment, twenty times, and compare what each reports with the selection on disk.

**Acceptance Scenarios**:

1. **Given** two windows that show the same selection, **When** both go back at the same moment, **Then** exactly one succeeds, the other is refused because the selection has changed, and the selection has moved one step.
2. **Given** another program that is changing this selection and does not let go, **When** the person goes back, **Then** nothing changes and the monitor says that another program is using the selection.

### User Story 3 - Both accounts are kept (Priority: P2)

A person adds one account to the key file in one window and another account in a second window.

**Why this priority**: The account that is lost was reported as saved. The person has to find and enter the key again.

**Independent Test**: Let several programs each add a different test account at the same moment and count the accounts in the file.

**Acceptance Scenarios**:

1. **Given** one key file, **When** two windows add different accounts at the same moment, **Then** both accounts are in the file.
2. **Given** another program that is using the key file and does not let go, **When** the person saves an account, **Then** the file is unchanged and the window says that the account was not saved and why.

### Edge Cases

- The log does not exist yet: it is made, with the first entry as its first line.
- The log cannot be written at all (for example, the folder is write-protected): a batch goes on as today; the caller learns that the entry is not there.
- The last line lacks only its line end: it counts as a whole line and the new entry follows on the next line.
- A program ends while it holds a file: the next program can go on at once.
- One window goes back twice, one after the other: both steps count, as today.
- The key file does not exist yet and two windows add an account: one file with both accounts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every entry added to the event log of a batch run MUST be in the log, whole and on a line of its own, also when several programs add entries at the same moment.
- **FR-002**: The same MUST hold for the progress list of an interleaved batch.
- **FR-003**: After a cut-off last line, a new entry in either file MUST start on a new line. The existing text MUST stay byte for byte as it is.
- **FR-004**: The text of a normal entry in either file MUST stay byte for byte as it is written today.
- **FR-005**: One stall MUST give one stall entry, however many programs watch the run. Two programs see the same stall when the time of the last progress that they read is the same; a later progress and a new standstill are a new stall. When the log is held for longer than 2 seconds, the stall entry is left to the next watch that looks; the person is still told about the stall. Whether a stall has its entry is looked up in the event log itself, under its lock: a stall entry later than the last progress is that entry. `stall.json` is written after the entry and decides nothing.
- **FR-006**: When another program holds one of these two files, an entry other than a stall entry MUST wait for at most 2 seconds and is then added without the turn, on a line of its own. A held file MUST NOT stop a batch.
- **FR-015**: The start line of a song MUST be whole, on a line of its own and on the disk before the song is sent. When it can't be written at all, the song MUST NOT be sent and the batch MUST stop with the reason. MG-4707 does this on main (`factory.event_unsaved`): no attempt is kept, and the next start of the batch sends the song. This feature adds only that the line is whole and on the disk.
- **FR-007**: In the experiment monitor, going back to the earlier selection MUST be one step: check that the selection is the one that the person saw, note it in the journal, change it. Of two programs that go back from the same selection, exactly one MUST succeed, and the other MUST be refused with today's message that the selection has changed.
- **FR-008**: FR-007 MUST hold for older result folders and for folders with a revision store.
- **FR-009**: When another program is changing the selection for longer than 2 seconds, going back MUST change nothing and say that another program is using it. The wait for the journal counts into these 2 seconds. When the journal can't be written before the change, nothing changes and the monitor says so. When the selection has changed and only the closing journal line is missing, going back counts as done, and the monitor says: "The selection went back to VERSION, but its journal could not be completed. Don't go back again for this step." The words "nothing changed" MUST be used only when the selection on disk is still the one that the person saw.
- **FR-010**: Saving an account in the key file MUST keep every account that another program has saved before it.
- **FR-011**: When another program is using the key file for longer than 2 seconds, saving an account MUST leave the file as it is, say so and ask for the key again, since the form is already empty. A lock that can't be made MUST be named as that, here and in FR-009, and not as another program.
- **FR-012**: No message, log or test output MUST hold key text.
- **FR-013**: Existing files MUST stay readable and MUST NOT be repaired or rewritten for this feature.
- **FR-014**: When a line of the progress list could not be written, the batch MUST go on and tell the person which position is missing in the list.

### Key Entities

- **Event log**: One line per event of a batch run: time, kind, song, attempt, state, code. It tells what happened; nothing is sent because of it.
- **Progress list**: One line per handled position of an interleaved batch.
- **Selection**: The chosen version of a title in a result folder, with a number that goes up by one at each change, and the earlier choices.
- **Key file**: The person's own file with Claude accounts. It is written only when the person saves an account.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-006**: With an event log that can't be written, 0 songs are sent; after it can be written again, the next start of the batch sends every song exactly once (MG-4707's test).
- **SC-001**: 8 programs that add 100 entries each at the same moment, to a log that ends in a cut-off line, leave 800 whole new lines, each once, for both files.
- **SC-002**: In 20 of 20 races of two programs that notice one stall, the log has exactly one stall entry.
- **SC-003**: In 20 of 20 races of two programs that go back from the same selection, one succeeds, one is refused as changed, and the selection's number goes up by one.
- **SC-004**: 6 programs that each save a different test account at the same moment leave 6 accounts in the file, in 10 of 10 races.
- **SC-005**: With a file held by another program, an entry is in the log within 4 seconds; going back and saving an account end within 8 seconds with every byte of the files unchanged.

## Assumptions

- The progress list only tells. The event log also decides about paid requests: from MG-4833 on, a song counts as sent when the log holds its start line. So a start line that can't be written stops the send (FR-015). For every other entry of the log, an entry that is added without the turn is better than no entry, and a missing one never stops a batch.
- An entry that is added without the turn is still whole and on a line of its own, so it also serves as a start line.
- The order of entries from two programs at the same moment does not matter. Each line has its own time or position.
- 2 seconds are long enough: a program normally holds a file for a few milliseconds.
- Only programs with this feature take turns. An older program that runs at the same time does not.

## Out of Scope

- The seven waits for the usage state file: MG-4927.
- A way for the person to settle a damaged line: MG-4919.
- Other files of a run (status, stall record) beyond the one stall entry.

## Dependencies

- MG-4774: the shared way to add a line to a log.
