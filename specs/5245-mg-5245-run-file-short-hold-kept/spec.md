# Feature Specification: A short hold on a run file by another program doesn't end a batch

**Feature Branch**: `feat/mg-5245-run-file-short-hold-kept` (from main at 06b817af03)
**Created**: 2026-12-27
**Status**: Draft
**Input**: MG-5245. OneDrive or a virus scanner holds a file of a song batch for a moment. The program tries for 31 ms, gives up and ends the batch, sometimes with the false reason that another runner took the folder over. Backups and the copy made before a song is upgraded give up without any second try.

## Background: what was seen and read

- Seen once on 2026-12-27: a batch in a stop test ended with "the record could not be rewritten". It did not come back in 20 repeats, and the program that held the file was not found.
- Measured on this Windows on 2026-12-27: while any other program has a file open, it can't be replaced, however generously that program shares the file. A folder can't be renamed while a file in it is open. Reading fails only when the other program shares nothing.
- The runner renews its lock file every 30 seconds. That is the most frequent write of a batch. One failed write, or one failed read, counts as "another runner took this run folder over" today.
- An outside reader found on 2026-12-27 an order of events in which a song is sent twice, in today's program too: a runner is about to replace its lock, its computer sleeps, a second computer takes the folder and sends the next song, the first one wakes and puts its own name back. FR-015 and FR-016 close it.
- Another runner may take a folder when the lock has not been renewed for more than 120 seconds, or when the runner's program is gone.
- The whole reading is in the lead's report on songs in synced folders (27 December 2026), rows 5, 6, 9 and 10.

## Clarifications

### Session 2026-12-27

Unattended run. "Lead" marks the lead's order of this day; the others are the recommended, reversible defaults.

- Q: How long does a save wait for a file that is in use? → A: 2.5 seconds in batch work and in the command-line programs, 0.25 seconds on the window's own thread (lead: 2 to 3 seconds, and shorter for the window so that it doesn't freeze).
- Q: Which errors are waited for? → A: Only "another program has the file open". A folder in the file's place, a read-only file, a missing right or a full disk is reported as fast as today (lead).
- Q: The lock can't be renewed for longer. When does the runner stop? → A: Both times count from the last renewal that succeeded. From 90 seconds on it starts no song. When a try that began after more than 120 seconds fails too, it stops and says why: from 120 seconds on another runner may take the folder (lead: longer than the takeover time; the 30 seconds between are the safety distance).
- Q: The lock can't be read when a song is about to start. → A: The song is not started, because a takeover can't be ruled out. The runner looks again every second, until the lock can be read or it has waited for more than 120 seconds.
- Q: The runner was asleep (computer in standby) and wakes after more than 120 seconds. → A: It first renews its lock, with the same exclusion that a takeover uses, so that never both succeed. If the lock then names another runner, it stops as today.
- Q: The ledger's AC-4 asks that the studio's own readers open files with sharing. → A: They do so already, but the measurement shows that sharing doesn't let a file be replaced. What helps is the longer wait, and that the studio's readers close a file at once after reading. No reader is changed.
- Q: Which folder renames wait? → A: The copy made before an upgrade, the backups, and the restore of a backup, which works in the same way.
- Q: Does a song that waits for the lock hold up the others? → A: No. Songs already running end, are saved and are shown meanwhile.
- Q: What does the person see while a song waits for the lock? → A: After 5 seconds one line, once per wait: which file is held and that no song starts until it is free.
- Q: A song passes the check, and then its program needs seconds to start. → A: The same rule is asked once more directly before the start. A song that is stopped there was not sent. When only the lock is in the way, the booked song waits in its place and everything is asked again before its start, the usage too when the figures are too old by then (lead, ruling 465). It stays one attempt, and it counts as sent only when it starts. When the 120 seconds pass, the song is refused, nothing is kept back for it from the cost cap, and the text at the end says that it is sent by a rerun.
- Q: The first runner has a song under way when the second one takes the folder. → A: As today: the first runner lets the song end and saves it, starts nothing more and leaves the status to the second one. The second runner marks the song as uncertain and never sends it by itself.
- Q: What if the lock is wrong all the same? → A: The song's own folder decides (lead, ruling 464). A song is started only when its attempt is the one that this run expects, and the attempt's folder is made in one step that fails when it is there. A wrong lock can then stop a run, but it can't cost a second payment.
- Q: The log or a song's folder can't be read, so nobody can tell whether the next song was started before. → A: That is a third answer beside "started" and "not started" (lead, ruling 465). The song waits as for the lock, and after 120 seconds the run ends with the name of the file. No song is left out for a reason that nobody has seen.
- Q: Which clock counts the 90 and 120 seconds? → A: A clock that never goes back, and the time of day; the longer of the two (lead, ruling 464). The first one is right when somebody sets the clock, the second one after standby.
- Q: Where does the window say what a batch waits for? → A: In the line that shows the state of the run. The reason of the end stands there too (lead, ruling 464).
- Q: The approval of the plan can't be read because a program holds it. → A: The run pauses as today, but the text says that the file is in use. It doesn't ask for a new approval.
- Q: May a folder rename that the window itself does wait longer? → A: Yes, up to 1 second in all (lead, ruling 463): a person started it, and a failure costs more than a second. Everything else on the window's thread stays at 0.25 seconds.
- Q: Linux and macOS? → A: There an open file doesn't stop a replacement or a rename. Nothing waits there; the rules of the lock (FR-005 to FR-009) hold on every system.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The batch goes on while a scanner looks at its files (Priority: P1)

A person starts a batch of songs and leaves. During the night a virus scanner or a sync program opens files of the batch for a moment, again and again. In the morning all songs are there.

**Why this priority**: Without it, one look of a scanner ends a night's work.

**Independent Test**: Run a batch with a stand-in for Claude, and let a second program hold one file of the run for 0.5 and for 2 seconds at the moment in which it is rewritten.

**Acceptance Scenarios**:

1. **Given** a running batch, **When** another program holds a song's record for 0.5 seconds or for 2 seconds while it is rewritten, **Then** the record is written, the batch goes on, and every song was sent once.
2. **Given** a running batch, **When** another program holds the runner's lock file for 0.5 seconds or for 2 seconds while it is renewed, **Then** the batch goes on and no line says that another runner took the folder.
3. **Given** a record that another program holds so that nobody can read it, **When** the batch reads it and the hold ends within 2 seconds, **Then** it gets the record's content and doesn't treat the record as missing.
4. **Given** a hold that ends within 2 seconds, **When** the batch writes a line to its log, **Then** the line is there.

### User Story 2 - No song is ever paid twice (Priority: P1)

A person has two runners for one folder by mistake: a second window, or a second computer. The first one loses the folder to the second one. It must notice this before it starts its next song.

**Why this priority**: More patience must not cost money. A runner that is only "held up" and a runner that has lost the folder look alike for a moment.

**Independent Test**: Let one runner lose its lock to a second one between two songs, with and without a file hold, let the second one finish, and count the sends of every song.

**Acceptance Scenarios**:

1. **Given** a runner whose lock file names another runner, **When** its next song is due, **Then** the song is not started, the run ends with the takeover text, and the other runner's lock stays as it is.
2. **Given** a lock file that nobody can read, **When** the next song is due, **Then** the song is not started before the lock can be read and names this runner.
3. **Given** a lock file that can be read but not renewed for 90 seconds, **When** the next song is due, **Then** the song is not started before the lock is renewed.
4. **Given** a lock that wasn't renewed for more than 120 seconds, **When** the first runner tries to renew it and a second runner takes the folder at the same moment, **Then** exactly one of them has the lock afterwards, and only that one starts songs.
5. **Given** a first runner that lost the folder after some songs, **When** the second one has finished the batch, **Then** the sends of both together are one per song.
6. **Given** a second runner that has already started the next song, **When** the first runner's name stands in the lock again and that song is due, **Then** the first runner doesn't send it, logs it and goes on with the song after it.
7. **Given** a song that is booked and whose program is about to start, **When** another runner takes the folder at that moment, **Then** the song isn't started.
8. **Given** a booked song that finds the lock unreadable, **When** Offline, Stop or Pause is chosen, a usage limit is reached or another song stops the run before the lock is free, **Then** the song isn't started.
9. **Given** the same song, **When** the lock is free again and nothing else has changed, **Then** the song is started once, as the same attempt.
10. **Given** the same song, **When** the lock isn't free for more than 120 seconds, **Then** the song is refused and not sent, the run ends with the reason, and the text names the rerun that sends the song.
11. **Given** the same song, **When** the runner is ended while the song waits, **Then** the next Start doesn't send it, lists it as uncertain, and a rerun sends it.
12. **Given** a log that another program holds so that nobody can read it, **When** the next song is due, **Then** the song waits, and no line says that another runner has started it.
13. **Given** a lock file that somebody deleted, **When** the next song is due, **Then** the song is not started and the run ends with the text that the lock is gone.

### User Story 3 - A long hold is told truly and loses nothing (Priority: P2)

A person comes back to a batch that stopped, because a program held a file for minutes. The text says which file it was. The songs that were paid are there after the next Start.

**Why this priority**: The old text sent people looking for a second runner that never existed.

**Independent Test**: Hold the record, and in a second run the lock file, for longer than the limits, read the text, release the file and start again.

**Acceptance Scenarios**:

1. **Given** a song's last record that stays held for longer than 2.5 seconds, **When** the batch gives up, **Then** its text names the record's full path and says that another program has it open; the reply is kept.
2. **Given** the run of scenario 1 after the hold has ended, **When** the person starts it again, **Then** the finished song is found and kept without a new send, and the remaining songs are made.
3. **Given** a lock file that can't be renewed for more than 120 seconds, **When** the runner stops, **Then** its text names the lock file and the time, and doesn't speak of another runner.
4. **Given** a song that has waited for the lock for 5 seconds, **When** it goes on waiting, **Then** the command line and the window say once which file it waits for; when the wait ends, the window shows the run's state again.
5. **Given** a song that waits for the lock, **When** Stop is asked, **Then** no song starts any more within 3 seconds, and the run ends within 10 seconds.
6. **Given** an approval that another program holds for longer than 2.5 seconds, **When** the next song is due, **Then** the run pauses, says that the file is in use, and doesn't ask for a new approval.
7. **Given** a read-only file or a folder in the file's place, **When** it is to be replaced, **Then** the refusal comes within half a second and doesn't blame another program.

### User Story 4 - Backups and upgrades survive a scanner, too (Priority: P2)

A person upgrades a big song. The scanner is still reading the fresh copy when the program wants to give it its final name.

**Why this priority**: The song is safe in this case even today, but the person gets an error for something that a second of patience solves.

**Independent Test**: Hold a file in the unfinished folder of a backup, of the copy before an upgrade and of a restore, for 0.5 and for 2 seconds.

**Acceptance Scenarios**:

1. **Given** a file in the unfinished folder that is held for 0.5 or for 2 seconds, **When** a backup, the copy before an upgrade or a restore is finished outside the window's thread, **Then** it succeeds.
2. **Given** a file there that stays held for longer than the limit, **When** the program gives up, **Then** the text names that file, nothing half-finished remains under a final name, and the song isn't changed.

### User Story 5 - The window stays usable (Priority: P2)

A person works in the studio while OneDrive holds a file that the window itself wants to write.

**Why this priority**: The longer wait must not turn into a frozen window.

**Independent Test**: On the window's thread, replace a file that stays held, and measure the time.

**Acceptance Scenarios**:

1. **Given** a file that stays held, **When** the window's own thread wants to replace it, **Then** it gives up after about 0.25 seconds and reports as today.

### Edge Cases

- The hold ends just when the wait ends: there is one last try after the wait.
- Several programs hold the file one after the other: the limit counts for the whole wait, not for each one.
- The lock file is missing: nobody holds it, so another runner may take the folder at any time. The runner stops as today, but the text says that the lock file is gone. A renewal never makes a missing lock again.
- The lock file can be opened and is damaged: as an unreadable one, but the texts of FR-008 and FR-013 then say that it can't be read, not that another program has it open.
- Stop or Pause is asked while a song waits for the lock: it is obeyed at the next look, within about a second.
- The runner ends while its lock file is held: the lock is removed after the hold, within the limit. If that fails, the next runner waits for the takeover time as today.
- Two sends run at once and one file is held: the other song goes on; it isn't stopped for it.
- The computer sleeps in the middle of a renewal, also of one that has reserved the lock: another computer may take the folder then. When the first one wakes, its replacement can still come through. The songs of the second one are safe by FR-015, and the first runner gives back only a reservation that it made itself. This real standby is not tested, because nothing can plant it; the tests plant the state that it leaves behind.
- Somebody sets the clock back: the 90 and 120 seconds go on by the other clock (FR-018), and the next renewal writes the new time.
- Two computers have different times: a takeover can come earlier than after 120 seconds of the first runner. It then finds the other name at its next look; if it has just replaced it, FR-015 keeps the songs apart. Two computers that only copy a folder to each other have no common file at all: that is MG-5251.
- A reservation is left behind by a runner that ended just then: a late renewal waits for it. If that takes too long, the end says so and doesn't blame a held file.
- The log is held for longer than the limit when a line is to be written: the line is missing, as today, and the songs go on; when it can't be read either, the next song waits (FR-015). A log that was deleted during the run can't be read any more: the run ends after 120 seconds, and the next Start asks what it asks today.
- A booked song waits, and then the lock is ready and not ready in turn: the 120 seconds count from its first wait after the booking until it starts.
- A booked song waits while another job of the same run waits longer and ends the run: the booked song isn't started any more, also when the lock is free then. The text at the end names it and its rerun.
- The log or a song's folder can't be read any more just as the run starts: the run isn't started, and the text names the file. No song is left out without a word.
- The receipt of a reply is held for longer than the limit: it is logged as today, and the song goes on. The status is held: the next change writes it again.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a file can't be replaced because another program has it open, the save MUST try again until it succeeds or 2.5 seconds have passed. On the window's own thread the limit MUST be 0.25 seconds.
- **FR-002**: Other reasons (a folder in its place, a read-only file, a missing right, a full disk) MUST NOT be waited for longer than half a second. The old file MUST stay complete until the new one takes its place.
- **FR-003**: When the wait is over, the text of the save MUST name the file and say that another program has it open.
- **FR-004**: When a record, status, consent or lock file of a run can't be opened for reading because another program holds it, the reading MUST be tried again within the limits of FR-001. A missing or damaged file MUST be answered at once. The same MUST hold for adding a line to the run's log and for removing the runner's own lock.
- **FR-005**: One failed renewal or reading of the runner's lock MUST NOT count as a takeover. A takeover MUST be reported only when the lock can be read and names another runner.
- **FR-006**: A runner MUST start a song only when it has just read its own name in the lock and its last renewal is less than 90 seconds old. Otherwise the song MUST wait; it MUST look again at least every 4 seconds (one second of rest and one try to renew) and obey Stop and Pause within 3 seconds. The rule MUST be asked when the song is booked and once more directly before its program starts. The wait for the lock MUST NOT hold up the saving of the songs that are under way; only the files that a booking writes itself may do so, each within the limit of FR-001.
- **FR-007**: A lock that names another runner MUST be noticed before the next song starts, also when the song waits.
- **FR-008**: When a try to renew the lock fails that began more than 120 seconds after the last success, or when a song has waited for the lock for more than 120 seconds, the runner MUST start no further song, MUST let the running ones end and be saved, and MUST end with a text that names the lock file, the reason and the seconds since the last success (or of the wait, if that is longer). For a damaged lock file the text MUST say what to do with it, because a new Start is refused while it is there. It MUST NOT speak of another runner unless one is named there.
- **FR-009**: A renewal that comes 90 seconds or more after the last one MUST exclude a takeover at the same moment: of two programs exactly one has the lock afterwards.
- **FR-010**: After a renewal has failed, the next try MUST begin at most 5 seconds later, also while no song is due.
- **FR-011**: When a song's last record can't be saved within the limit, the batch MUST stop, name the file, keep the reply, and take it from the disk at the next Start without a new send. When the reply's receipt was saved, the text MUST say that the answer is safe and isn't sent for again.
- **FR-012**: The final rename of a backup, of the copy before an upgrade and of a restore MUST wait as in FR-001, on the window's own thread up to 1 second. When it fails, the text MUST give the name of the file that is held, if it can be found (the name alone, because these messages carry no folder).
- **FR-013**: When a song has waited for the lock for 5 seconds, one line MUST say so and name the lock file, once per wait.
- **FR-014**: The command `factory` and the window MUST follow the same rules, because they use the same runner.
- **FR-015**: A runner MUST send a song only when its attempt is the one that this run expects: none before it for a normal song, exactly one more than at the start of the run for a rerun. The folder of the attempt MUST be made before the send in one step that fails when it is there, on every system. There are three cases: (a) no such attempt: the song is this run's; (b) the attempt was really seen, as a folder or as its line in the log: nothing is sent for this song, a line is logged, and the next song comes; (c) it can't be told, because the log or the song's folder can't be read: the song MUST wait as in FR-006, and after 120 seconds the run MUST end with a text that names the file. When it couldn't be told at the start of a rerun either, the folder of the attempt alone decides.
- **FR-016**: A renewal MUST NOT wait between reading the lock and replacing it. When the replacing fails because of a hold, the renewal MUST begin again with the reading, the age and, from 90 seconds on, the reservation of FR-009. A reservation MUST be given back only by the runner that made it. The removal of the lock at the end of a run MUST read the name again before every try.
- **FR-017**: After any wait for the lock, a song MUST start only after all looks were asked again: another runner, Stop, Pause, Offline, the approval, the program check, the cost cap, the quiet times, and the usage where the route has one; figures that the gate wouldn't take any more MUST be read anew. A booked song keeps its attempt while it waits and MUST NOT be counted or reserved a second time. A song that is refused after the wait MUST NOT count as sent and MUST NOT keep anything back from the cost cap. Once the run has ended itself, a booked song that waits MUST NOT start.
- **FR-018**: The 90 and the 120 seconds MUST be the longer of two measures: a clock that never goes back, and the time of day. No wait for the lock or for the log MAY go on without an end: a song's wait for each of them counts from its first look that failed, once at the gate until it is booked and once more after the booking until it starts, also when the file is free in between. So a song waits for the lock at most twice 120 seconds.
- **FR-019**: The window MUST show the line of FR-013 while the wait lasts, and the reason of FR-008 when the run has ended.
- **FR-020**: When the approval can't be read because another program holds it, the run MUST pause with a text that says so, and MUST NOT ask for a new approval. The same MUST hold at the last look before a booked song starts.

### Key Entities

- **Run file**: a file in a batch's folder: a song's record, its reply receipt, the status, the consent, the log, the runner's lock.
- **Runner's lock**: names the runner that may start songs in the folder and the time of its last renewal.
- **Hold**: another program has a file open, so that it can't be replaced, or not even read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With a hold of 0.5 seconds and of 2 seconds on a record, on the lock and on a file in an unfinished folder, 100% of the batches, backups, upgrade copies and restores finish, and every song is sent exactly once.
- **SC-002**: With a runner that loses its folder, with and without a hold, and also when its name comes back into the lock afterwards, the number of sends per song is never more than one.
- **SC-003**: With a hold beyond the limit, every text names the held file, and after the next Start no paid reply is missing.
- **SC-004**: The window's own thread never waits for longer than half a second for one held file, and for the final rename of a backup, an upgrade copy or a restore never longer than 1.5 seconds.
- **SC-005**: With the old wait of 31 ms put back, the tests of SC-001 fail.
- **SC-006**: Without any hold, 50 songs with the stand-in take at most 5% longer than before or at most 1 second longer, whichever is more; compared are the middle values of 5 runs each, one job, on the same computer in turn.

## Assumptions

- The program can't rely on two computers having the same time. The lock's times are made for runners with nearly the same time; FR-015 doesn't depend on any clock.
- The programs that hold files are sync programs, virus scanners, search indexers and backup programs; their holds usually end within 2 seconds.
- MG-5240 changes the limits and counts of paid work and doesn't touch the song runner; the two features can join in any order.
- The record of a test batch beside the song uses the same save and so gets the longer wait without a change of its own; the studio submits it on a thread beside the window's.

## Out of scope

- One song on two computers (MG-5251), the folder for new songs (MG-5250), key files in synced folders (MG-5252).
- The song file itself: its database has its own waits.
- Single-file renames of exports, renders and loudness copies: a failure there is reported at once and the person repeats the export.
- An automatic new try of a failed autosave.
