# Feature Specification: Usage holds survive a cleaned temporary folder

**Feature Branch**: `feat/mg-4858-4853-guards-kept`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4858 (MONEY, VALUE 5): "Holds for Claude Code usage live in the user's data folder, not the temp folder (Z-4; ruling 294; with MG-4693)."

**The gap in this version** (read in the code at 5403759da5): the login's usage record is one small file in the system's temporary folder. It holds the
24-hour hold after Claude Code reported extra usage, the stop that only a person may clear, and the count of failed readings. When a clean-up removes the
file, a missing file counts as "no hold", and paid sends go on. Two programs with different temporary folders do not see each other's holds.

**Words**: *refused limit* = the weekly or the five-hour limit of the login for which Claude Code refused a send. *Usage record* = that file with the notes beside it, one per login. *Reading* = the five-hour and weekly figures, read from Claude Code.
*Typed figures* = figures a person enters. *Earlier version's place* = the temporary folder. *Oldest record* = the one record for
all logins that versions before MG-4198 kept there; it counts for the login it names. *Last look* = the check right before Claude Code is started.

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is the writer's careful default, not an answer of the owner.

- Q: Does a record that exists but can't be read allow a new reading, as a missing one does? → A: No. It keeps refusing readings and sends, as MG-4198 decided: a stop that only a person may clear can be in it. The message names the file.
- Q: Are figures in the earlier version's place used? → A: Only a refused limit, which holds. An allowed figure is left out, so the usage is read anew once after the update.
- Q: Is the old record removed after it was taken over? → A: No, it stays as it is, because an earlier version of the program may still use it.
- Q: How long does a refused limit count? → A: Until its own reset time, or until a reading made by the program itself, after the refusal and after the takeover, shows that window below 100% (ruling 332, which replaces ruling 320). Typed figures never end it.
- Q: What if the reset time of a refused limit is not known, or an old record names one time for two refused limits? → A: It counts until such a reading. When its longest window (7 days or 5 hours) has passed since the refusal, the next reading that succeeds ends it, unless that reading shows the window at 100% or refused.
- Q: Does `--wait-for-reset` wait for a refused limit? → A: Yes, taken over or not, and no song is marked.
- Q: What if an earlier version writes a new hold after that? → A: The changed old record is taken over again; the stricter counts.
- Q: Do typed figures end the need for a reading after the record was lost? → A: No. A stop or a refused limit that Claude Code itself reports can only come back through its own answer; a person may type yesterday's figures. A usage reading does not show extra usage either, so an extra-usage hold that was in the lost record can't be found again; the message says that a hold may have been in it.
- Q: What if the reading keeps failing after the record was lost? → A: Nothing is sent, and the message says that there is no way around the reading and what to put right. A step by which a person confirms it instead would be new consent wording, which is the owner's to decide.
- Q: Which program sees which sign of earlier calls? → A: The marks: every program. The count of started calls and the usage log: only the program that keeps them, the studio. So every program writes the used mark before its own first start.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A hold outlives the temporary folder (Priority: P1)

A person whose login is held because further sends could cost money cleans the temporary folder. The hold still counts.

**Why this priority**: losing it lets paid sends go on that the person did not approve.

**Independent Test**: set a hold, empty the temporary folder, start again: no send, the same message.

**Acceptance Scenarios**:

1. **Given** an extra-usage hold, **When** the temporary folder is emptied and the program starts again, **Then** a send is refused with the same message and the hold's end time.
2. **Given** the stop that only a person clears, **When** the temporary folder is emptied, **Then** no reading starts until a person clears the stop.
3. **Given** two programs with different temporary folders, **When** one records a hold, **Then** the other is held too.
4. **Given** a help text of Claude Code in the temporary folder that another program put there, and none in the user's own data, **When** the program needs the help text, **Then** it asks Claude Code itself, keeps the answer in the user's own data, and never uses the one in the temporary folder.

### User Story 2 - Holds of an earlier version are taken over (Priority: P1)

**Why this priority**: without it the update itself would lose every hold.

**Independent Test**: put a hold in the earlier version's place, start the new version, empty that place: still held.

**Acceptance Scenarios**:

1. **Given** a hold only in the earlier version's place, **When** the new version looks at the holds, **Then** it holds, and it still holds after that place is emptied.
2. **Given** a hold in one place and a looser record in the other, **Then** the stricter counts, whichever place it is in.
3. **Given** a stop that was taken over and then cleared by a person, **When** the program looks again, **Then** the stop does not come back from the unchanged old record.
4. **Given** an old record that cannot be read, **Then** nothing is sent and the message names that file; and when that place is emptied afterwards, **Then** nothing is sent before the usage was read.
5. **Given** the stop of scenario 3 and an old record that changed otherwise but still has the same stop, **Then** the stop does not come back; a newer stop counts.
6. **Given** a hold that stands only in the oldest record, **Then** it is taken over; the oldest record of another login is ignored.
7. **Given** a refused limit in either place and its reset time, **When** a person types figures below 100% and sends, **Then** nothing is sent and the message names the reset time; from the reset time on the limit no longer holds.
8. **Given** the same, **When** the program reads the usage after the takeover, **Then** the limit ends if the reading shows that window below 100%, and stays if it shows 100% or only the other window.
9. **Given** a weekly and a five-hour limit refused one after the other, **Then** each counts until its own reset time.
10. **Given** a refused limit without a reset time, or an old record with one time for two refused limits, **When** less than its window (7 days or 5 hours) has passed since the refusal, **Then** it holds until such a reading; the message says that the time is not known. **When** more has passed, **Then** time alone still ends nothing: the next reading that succeeds ends it, unless it shows that window at 100% or refused, and a failed reading never does.
11. **Given** a refused limit and a batch with `--wait-for-reset`, **Then** the batch waits, marks no song, and sends every song after the limit has ended. **Given** a batch without it, **Then** it ends with exit 5 (weekly) or 4 (five-hour) and marks no song.
12. **Given** a refused limit and typed figures in the send window, **When** the person presses Send, **Then** the usage is read and nothing is sent at that press.
13. **Given** a send that Claude Code refuses for the weekly or five-hour limit without naming a figure, **When** a person types figures and sends again, **Then** nothing is sent until the reset time.
14. **Given** the same and a record that cannot be written, **Then** this program's next send is refused with the same code.
15. **Given** a limit stored by another program during the last look before the last song of a batch, or a song of an interleave, **Then** scenario 11 holds for that song.
16. **Given** a refusal that the send window has just shown, **When** the person presses Send again, **Then** the usage is read from Claude Code.

### User Story 3 - A lost record is not "no hold" (Priority: P1)

**Why this priority**: ruling 294: a file that guards money is never guessed.

**Independent Test**: make one send, remove the usage record, send with typed figures: refused; after a successful reading: sent.

**Acceptance Scenarios**:

1. **Given** earlier calls and a missing record, **When** a send is asked for, **Then** nothing is sent before the usage was read anew, also with typed figures, and the message says so.
2. **Given** the same and a reading that fails, **Then** nothing is sent and the reason of the failure is shown; no figure is assumed.
3. **Given** the same and a reading that succeeds, **Then** the send goes by that reading.
4. **Given** a login that never sent anything, **When** the person types figures and sends, **Then** the first send works as today.
5. **Given** a batch with typed figures that sent one song, whose reply named no limit, and a record removed since, **When** the batch goes on, **Then** it pauses with exit 4 and starts nothing.
6. **Given** a send that passed its first check, **When** another program writes a hold, or the record goes, before Claude Code is started, **Then** nothing is started.
7. **Given** a login that never sent anything, **When** a send is held back by any other check right before the start, **Then** the login still counts as unused.

### User paths

```
PATH      command: midigenesis_ws factory run --arm ARM.json --pool POOL.json --run DIR --jobs 1 --fake-claude FAKE
INPUT     3 songs, typed figures; the earlier version's place holds an extra-usage hold
SEES      exit 5; cli.usage.extra_usage and the hold's end time
STORED    song 1 has a refused attempt and no answer; the usage record in the new place holds the hold
KILL      empty the earlier version's place and run again: still exit 5, no start
NOT       no hold: 3 songs sent
TEST      cli.factory_hold_before_start (extended)
```
```
PATH      window: the Claude Code send window (offscreen), typed figures, the usage record removed after a first send
SEES      pressing Send reads the usage first and sends nothing; the second press sends
TEST      gui.cli_send_preview (extended)
```

### Edge Cases

- An earlier version of the program still runs and writes a new hold in its place: a changed old record is taken over again; the stricter counts.
- A person stops a send after its start was recorded, in the moment before Claude Code runs: nothing is sent, but the login counts as used. At most one more usage reading is needed later; this is the strict side and stays.
- Claude resets a limit earlier than announced: the next reading by the program ends it.
- A reset time further away than the window itself (7 days, 5 hours) counts only for that long from the refusal; looking again does not move the end.
- A refusal dated ahead of this computer's clock counts from now, and that is stored once.
- A refusal that arrives after a newer reading below 100% was stored holds nothing, for the weekly and for the five-hour limit.
- A refusal cannot be stored (full disk, locked or read-only record): this program holds its sends all the same; another program that runs at the same time does not know of it until it is stored. If the program ends first, the refusal is lost.
- A refusal that names neither the weekly nor the five-hour limit (a spend limit, one model's limit, an unnamed limit) is not stored here, and nothing is guessed about its end. Without `--wait-for-reset` the batch stops (exit 5) and names the song and the refusal: `factory.credit_limit`, `factory.model_limit` or, for an unnamed limit, `factory.spend_refusal`. With it, a spend limit and one model's limit stop the batch too. After an unnamed limit the usage figures decide: a window at its limit is waited for; figures under both limits stop the batch; while there are no figures the batch waits for them and sends nothing (MG-3910, ruling 376).
- At the last look a limit is found, but the folder of the song's attempt cannot be removed: the song keeps a refused attempt with the code; `factory rerun` sends it.
- The start line of that song is in events.log already, and MG-4833 counts a start line as a sent song. So the line `end ... pending CODE` is written before the folder is removed; only this whole line takes the start back. When it can't be written, the song keeps a refused attempt as above.
- The same settings folder written in two ways (`C:/x/login`, `C:\x\login\`) counts as two logins; MG-4944 changes that.
- The new folder cannot be made or written: nothing is started; the message names the file.
- The program stops between taking a hold over and noting that it did: the next look takes it over again. The result is the same: a refused limit that our record holds already keeps the time of the first takeover, and one that a reading ended meanwhile needs one more reading.
- The note of a takeover cannot be written (its name is taken, the folder is write-protected): nothing is started, and the message names the note's file. Without this check each look took the old record over again, and a refused limit without a reset time never ended (outside reader, 2026-12-29).
- Another login's record in the earlier version's place is ignored. On Linux and macOS a file there that belongs to another user of the computer is ignored too, so that user can neither stop nor loosen this person's sends.
- A file that cannot be read, planted there by a program of the same user, blocks sends until the person removes it; it never loosens anything.
- A note of extra usage in the earlier version's place whose time cannot be read holds, and is copied: it still holds when that place is emptied.
- A reading that an earlier version has started is not taken over: nobody would end it in the new place.
- An earlier version that still runs does not see the holds of this version; the two are not to be run side by side.
- The system names no folder for the user's own data: nothing is sent, and the message says so; no other place is guessed.
- Another program holds the record's lock for more than 10 seconds: nothing is started. The send window's own look can wait as long, once, while it takes an old record over.
- An allowed reading in the earlier version's place is not used: other users of the computer may be able to write there. Only what holds is taken.
- Typed figures while the record is missing: they never replace the reading.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The usage record, its notes and its locks MUST be kept in a folder of the user's own data, the same for the studio, the command line and the factory, whatever temporary folder each has.
- **FR-002**: Every hold in the earlier version's place MUST count from the first look, and MUST be stored in the new place then, before anything is started.
- **FR-003**: When both places have a record, the stricter MUST count: the later end of an extra-usage hold, a stop in either, the longer row of failed readings, the later time for the next reading, a refused limit in either, with the later reset time; a time that is not known counts as later than any other.
- **FR-004**: The program MUST NOT write, rename or remove anything in the earlier version's place, and MUST NOT take the same record over twice while the new record exists.
- **FR-005**: An old record that cannot be read MUST refuse sends and readings with `cli.usage.state_unreadable`, naming the file.
- **FR-006**: When the record is missing although earlier calls were made, every send MUST be refused with `cli.usage.state_missing` until a reading succeeded, or until a later reply brought its own figures; typed figures MUST NOT end this. A failed reading, or a restart, MUST NOT end it. The message MUST name the file, say that typed figures are not enough and how to read the usage, and say that nothing a person can do replaces the reading.
- **FR-007**: A record that exists but cannot be read MUST keep refusing sends and readings and MUST be left as it is (as today, MG-4198). The message MUST name the file, say that a stop only the person may clear and an extra-usage hold go with it, name what to look at before removing it, and say that the clearing command does not work meanwhile. Once the file is gone, FR-006 applies; the same holds for an old record that could not be read.
- **FR-008**: A login with no sign of earlier calls MUST be able to send as today. The record MUST be made before the first send is started; if it cannot be made, nothing is started and the login counts as unused as before.
- **FR-009**: In the send window a refusal by FR-006 MUST lead to a reading at that press, without a send.
- **FR-010**: The usage guard's limits, the 24 hours of an extra-usage hold and the waiting times after failed readings MUST NOT change. The one change of length is that of a refused limit: it held for as long as its reading is used (5 minutes), and now holds as FR-013 says.
- **FR-011**: The stored help texts of Claude Code MUST be kept in the user's own data too, and those in the temporary folder MUST NOT be used (part of MG-4693).
- **FR-012**: Every start of Claude Code for a send (send window, batch on the command line, Run page, Ask view) MUST ask the hold again right before it, while no other program can change the record, and MUST then write the used mark first and the record second. If that cannot be done, nothing is started. This comes after every other check before the start, so a send that another check held back writes neither. A failed write of the call counter after it leaves the record; that is harmless.
- **FR-013**: A refused limit, taken over or not, MUST refuse every send until its reset time, but no longer than its window (7 days, 5 hours) from the refusal. It counts also when Claude Code names no usage figure or no time with the refusal, or names the limit only in words, and whatever the source of the figures the send went by. It MUST end earlier when figures from Claude Code itself (a usage reading by the program, or a later reply), measured after the refusal and after the takeover, show that same window below 100%. A reply that carries only the weekly figure MUST NOT end a five-hour limit, and a value that is not known ends nothing before the longest possible window (7 days, 5 hours) has passed since the refusal; after that the next reading that succeeds ends the limit, unless it shows that window at 100% or refused, and a failed one never does. A refusal that cannot be stored MUST hold every further send of the same program until it is stored or ended. Typed figures MUST NOT end it. The weekly and the five-hour limit MUST each keep their own reset time. When the reset time is not known, only a reading ends it. The message MUST name the limit, its reset time or that it is not known, and how to read the usage.
- **FR-014**: With `--wait-for-reset` a batch MUST wait for a refused limit and MUST mark no song; without it the batch MUST end with the code of the limit and mark no song. Both hold for every song, the last one included, and also when the limit appears only at the last look before the start. In the send window a refusal by FR-013 with typed figures MUST lead to a reading at that press, without a send; after a refusal was shown, the next press MUST read the usage from Claude Code again, whatever figures were read before.

### Key Entities

- **Usage record**: per login: the last reading, the failed readings in a row, the next allowed reading, a started reading, the stop, the extra-usage hold, and new: for each refused limit its reset time and from when readings count; "a reading is needed before the next send".
- **Used mark**: a small file beside the folder of the usage record that says that the login had a record.
- **Taken-over mark**: which old record was taken over (a hash) and which stop it held.

## Success Criteria *(mandatory)*

- **SC-001**: With each kind of hold set and the temporary folder emptied, the message is the same as before, and 0 sends start (extra usage) or 0 readings start (the stop, the failed readings).
- **SC-002**: Two programs with different temporary folders see one hold.
- **SC-003**: For each kind of hold, in either place or both, the stricter one counts.
- **SC-004**: With the record removed after a send, 0 sends start before a successful reading, in the send window, on the Run page, in the Ask view and in a batch on the command line.
- **SC-006**: With a refused limit stored, 0 sends start before its reset time or a reading below 100%, whatever figures are typed, and 0 songs are marked in a batch.
- **SC-005**: On a real first start the first send works with typed figures and with a reading.

## Assumptions

- The extra-usage hold, the stop and the failure count keep the meaning they have today; the stop holds readings, not sends with typed figures.
- "Any sign of earlier calls" means: the login had a record (the used mark or a taken-over mark), the studio's count of started calls is above 0, the usage log holds a successful reading, or a record of the login, old or new, was there and could not be read (it is noted as the used mark). The marks are kept for each login; the count and the log are the studio's and are not, so a second login's first send in the same studio may need one reading.
- Not covered from MG-4693: the check of names of key variables, a failed write of the tool settings, and the kept copy of a failed report.
