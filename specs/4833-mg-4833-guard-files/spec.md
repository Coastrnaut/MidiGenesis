# Feature Specification: Files that guard money or an approval are never guessed

**Feature Branch**: `feat/mg-4833-guard-files-3` (id MG-4833, spec folder `specs/4833-mg-4833-guard-files`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4833, ruling 294: "a file that guards money, consent or approval is never guessed. If it can't be read, or it is missing
while other records show that it existed: paid sends stop, and the message names the file and what the person can do; nothing is
written over it; the program goes on only after the person has decided, and that decision is recorded. A file that was never there on a
first start stays 'nothing spent'." Sources: reading reports SWEEP-S (S-1, S-3, S-5, S-6, S-7) and R287 (rows 1 to 5).

## Background (facts at 9c3edf840f)

- The studio's Claude API route keeps a cost record, `claude-api/budget-journal.jsonl`. When it is gone, a new one starts at 0 and the
  cost limit has its full room again, although `projects/*/calls.jsonl` beside it still lists the paid calls
  (`src/ai/api_verb_route.cpp:333`). MG-4716 gives each song its own cost record in `claude-api/projects/<song>/` and only reads the
  shared one of earlier versions; the cost limit goes over all of them, and a missing record of another song counts as 0.
- Damaged lines of that record are left out of the sum (`src/ai/budget_journal.cpp:270-345`): one damaged amount gives 3.00 USD
  instead of 3.40 USD.
- `cli-route.json` keeps the person's cap on Claude Code calls and their count. MG-4793 refuses a file that cannot be read. A file that
  is gone still means "no cap, 0 calls".
- A song batch keeps its cost cap in `run.json`, one `record.json` for each attempt and the pilot's release in `release.json`. A cap that
  is not a number means "no cap"; a missing record costs 0 and hides a session limit or a safety stop; any `release.json`, also an empty
  one, releases the batch (R287 rows 1 to 5). A song without its folder counts as never tried and is sent again, although `events.log`
  names its start.

## Clarifications

### Session 2026-12-25

Autonomous run: each question is answered with a documented default (reversible).

- Q: With how much does a new cost record start after the person's decision? → A: With the earlier calls that are still known, each at its cost or its worst case, and never less than the old record still shows. Too much booked is safe; the person can raise the limit.
- Q: What is the person's decision for a batch with a lost attempt record? → A: Approving the plan again. It is a step the person knows, it is recorded in the approval, and it lists the lost records it covers.
- Q: Can the person also decide away an unknown safety stop? → A: No. Such a song is never sent again as it is; a new plan with other words is the way out.
- Q: Does a torn last line of the cost record stop everything after a computer crash? → A: No: the send had not started when its line was torn, and an amount that can be read counts.
- Q: Who may decide while a second program works on the same file? → A: Either. The decision is recorded under a lock; the second one finds the new file and uses it.

### Session 2026-12-25, after the outside judge and the merge with MG-4716

- Q: Which cost records does a send need? → A: All of them: this song's, the other songs' and the shared one of earlier versions. A record is gone when a call is booked in it or a decision about it is recorded. A song that never sent anything has none and sends as today.
- Q: What does "start a new cost record" replace? → A: Only the one record that the question names. Its old bytes are kept beside it, and the other records stay as they are. Its calls that can still be read keep counting; amounts that can't be read no longer count, and the question says how many.
- Q: How is a batch song treated that `events.log` names as started, but whose folder is gone? → A: As sent, with an uncertain outcome, at the planned worst case. The next start stops until the person approves the plan again. That plan never sends it again, also not as a rerun; the way out is to check the account and make a new plan for that song.
- Q: And when its start line is damaged? → A: The same when the line still names the song. When it names none, and no attempt with a folder or another line explains it, every song without a trace counts as sent.
- Q: When is a damaged line in the middle of a cost record "never sent"? → A: Only when it is a clean beginning of a record, which the program continued after. Any other line without a readable amount is an unknown amount and stops the reservation.
- Q: Who owns the rule for a resend beside a damaged list of calls, and the unique call numbers? → A: MG-4776 (its FR-008 and its code). FR-010 and FR-011 here are withdrawn.

### Session 2026-12-25, after research's recheck and ruling 349

- Q: What does a missing `events.log` mean when `runner.epoch` or the folder of an attempt is there? → A: Ruling 349: the log is lost. Paid sends stop, the file is named and the person decides. The new log says in a line of its own that an earlier one was lost, so a second approval does not forget it. When the folder of an attempt is gone and the log is there, the log decides.
- Q: What may be sent while a start line names no song, or the log is lost? → A: No song is sent again in that plan. Each start line that no known attempt explains counts at the planned worst case.
- Q: What happens with the planned request files of songs that are not sent now? → A: They stop nothing. A missing one is taken from the song list again, because the plan holds its sha256, and is written after the approval. Only a changed file of a song that would be sent is refused.
- Q: When has a cost record lost calls? → A: When the list of calls names a reservation, newer than the last decision, that the record doesn't hold. The names are compared, not the amounts. An older copy that was put back is found in the same way, and by its amount when it is from before the last decision (session 2026-12-26).
- Q: What becomes of the call count after "Start with new settings" while another window is open? → A: It starts again, and the other window can bring its higher count back. That is the safe side; the text says it.

### Session 2026-12-26, after research's second recheck and the merge with MG-4776

- Q: May a batch song whose record counts as lost be rerun after the person approved the plan again? → A: No, also when only its cost doesn't read. The approval covers the money, not the question whether a safety check stopped the song.
- Q: Is a cost record whole when it books less than the last decision about it did? → A: No. It is a copy from before the decision, or it was cut off, so it counts as damaged and the person is asked.
- Q: What does a second loss count? → A: What the last decision booked, and on top of it each later call that can still be read.
- Q: What is left when the disk is full, or the program ends, while a new cost record is made? → A: No cost record. Nothing was booked yet, so the next send asks nothing.
- Q: What does the person read when the plan file of a batch (`run.json`) is lost? → A: Its path, and that songs may have been sent. The advice is a new plan only for the songs that are still needed, never the whole batch again.
- Q: Can a new cost record be started while the decisions about the old one can't be read? → A: No. Nobody knows what the record was started with, so no amount is named, no question comes, and nothing is changed (third read).
- Q: Two calls hold the same reservation name, because a new record gives the names again. Whose booking does the end of a call settle? → A: Only one that names the same request. Otherwise nothing is settled, and the call stays counted at its worst case (third read).
- Q: Where does the person look first when a song's record is lost? → A: In the folder of the attempt; a paid answer may lie there in reply.txt (third read).
- Q: Does a list of calls that can't be read show that the shared cost record of earlier versions is lost? → A: Not when its song has its own cost record. MG-4776 refuses every send while that list can't be read and names it, and once the list can be read, its calls show whether the shared record was there. So nobody is asked to start a new cost record. A song without its own cost record still counts as a sign (first test run).
- Q: What does the list of things that need a person show for a lost record or an unreadable release? → A: Each one with its file and the step that helps, until the person has approved the plan or released the batch again (US4 scenarios 11 and 12).
- Q: What does a second start read while the first one is still writing the record of a song? → A: That a runner holds the batch, never that a record is lost. A record that every look misses is lost; one that is only being written is not, also for the list of things that need a person and for an approval (fifth test run).
- Q: Which older tests plant more than before? → A: Those that planted a sent song or a paid call without the record that a real run writes. SC-005 names each one, and each older check whose expected text changed. Only one way out is checked on fewer systems than before: "Close other programs", on Windows only (outside look at the last tick).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - My spending limit survives a lost cost record (Priority: P1)

The person set a cost limit for the Claude API and used part of it. The cost record is lost or damaged. The next send stops, the person
reads which file it is and what they can do. They put a copy back, or they start a new record that counts the earlier calls.

**Why this priority**: today the full limit is there again, and nobody is told.

**Independent Test**: send two songs with a stand-in for the provider, remove or damage the record, start again and send.

**Acceptance Scenarios**:

1. **Given** two recorded calls and no cost record, **When** the person sends, **Then** nothing is sent, no new record is made, and the
   message names the file and both ways out.
2. **Given** scenario 1, **When** the person starts a new cost record, **Then** the decision is recorded, the earlier calls count at
   their cost, or at their worst case when the cost is not known, and a send that does not fit into the rest is refused.
3. **Given** a cost record of another song, or the shared one of earlier versions, that is gone or can't be read, **When** the person
   sends for this song, **Then** scenarios 1 and 2 hold for that record, and one question is asked for each such record.
4. **Given** a cost record whose first line or an amount cannot be read, **When** the person sends, **Then** scenarios 1 and 2 hold, and
   the damaged file is kept under another name.
5. **Given** a cost record with a damaged line whose request is still named with its amount in another line, **When** the room is
   asked for, also by a second program, **Then** that amount counts once.
6. **Given** a first start, or a song that never sent anything beside other songs that did, **When** the person sends, **Then** it works
   as today.
7. **Given** calls whose amounts can't be read, **When** the person is asked about a new cost record, **Then** the question says how many
   no longer count and points to the Claude account.
8. **Given** a cost record that lost its last lines, or an older copy of it, and a list that names the call, **When** the person sends,
   **Then** nothing is sent, the message says how many recorded calls are missing, and a new record counts all of them.

### User Story 2 - My call cap survives a lost settings file (Priority: P1)

The person's Claude Code settings file is gone, or it cannot be read. Claude Code stays off until they put it back or press "Start with
new settings".

**Why this priority**: a lost cap means calls that count against the person's plan.

**Independent Test**: use up a cap, remove the file, start again, try to turn Claude Code on.

**Acceptance Scenarios**:

1. **Given** no settings file and a usage log, a proof budget or a recorded call, **When** the studio starts and the person turns Claude
   Code on, **Then** it stays off and the message names the file.
2. **Given** scenario 1 or an unreadable file, **When** the person presses "Start with new settings" once, **Then** they read what is
   lost and nothing changes; **When** they press it again, **Then** the decision is recorded, an unreadable file is kept under another
   name, and new settings are saved with Claude Code off.
3. **Given** a second program that takes the file away after Send was pressed, **When** Claude Code is about to start, **Then** nothing
   starts and no new file appears.
4. **Given** a file that can be read again, **When** the person presses "Start with new settings", **Then** nothing is replaced.

### User Story 3 - A call is never resent twice (moved)

MG-4776 owns the rule for a resend beside a damaged list of calls, with its code and its text. This feature adds none of its own.

### User Story 4 - A song batch never forgets its cap, its records or its release (Priority: P1)

**Why this priority**: a batch sends many songs without asking again.

**Independent Test**: plan a batch with a cap, send one song, spoil one file, start again.

**Acceptance Scenarios**:

1. **Given** a cap that is not an amount above 0, or a plan without the cap that the approval names, **When** the batch starts, **Then**
   nothing is sent and the message names the plan file.
2. **Given** an attempt record that is missing or unreadable, or whose cost is no number of 0 or more, **When** the batch starts, **Then** nothing is sent until the person approves the
   plan again; that approval lists the lost record, and its unknown cost counts at the planned worst case.
3. **Given** scenario 2 and another record lost later, **When** the batch starts, **Then** the person is asked again.
4. **Given** a song whose record or stream cannot tell whether a safety check stopped it, **When** the person reruns it, **Then**
   nothing is sent, also after a new approval.
5. **Given** a song that was sent, and then its folder or the folder of all songs is gone, **When** the batch starts, **Then** nothing is
   sent until the person approves the plan again, and after that this song is still not sent again.
6. **Given** a started batch whose `events.log` is gone, **When** the batch starts, **Then** nothing is sent until the person approves the
   plan again; after that no song without a folder is sent, and no song is sent again, also after a second approval.
7. **Given** a song folder that is gone, **When** the person reads the plan again and approves it, **Then** the songs that were never sent
   go on.
8. **Given** scenario 2 and the approval after it, **When** the person reruns the song whose record is lost, **Then** nothing is sent and
   the file is named.
9. **Given** a batch that sent songs and whose plan file is missing or can't be read, **When** it starts, **Then** nothing is sent, and the
   message names that file and advises a new plan only for the songs that are still needed.
10. **Given** a release that does not say who released the batch and when, **When** the batch goes on after the pilot, **Then** nothing is
   sent until the person releases it again; the old file is kept.
11. **Given** scenario 2, **When** the person looks at the list of things that need a person, **Then** it names the lost record's file and
   the step that helps; after the new approval it no longer names it.
12. **Given** scenario 10, **When** the person looks at that list, **Then** it names the release file and the command that releases the batch
   again; after the new release it no longer names it.
13. **Given** a batch that is running, **When** the person starts it a second time, **Then** nothing is sent by the second start and it says
   that a runner holds the batch; it asks nothing about records.

### Edge Cases

- The file is gone and nothing else is there: a first start, as today.
- The folder with the calls cannot be listed: it is not known, so it counts as "there was one".
- The decision cannot be recorded, or the old file cannot be kept under another name: nothing changes and nothing is sent.
- The file comes back while the person decides: it counts, and nothing is replaced.
- A torn last line of the cost record (the computer stopped while writing): what it was for was never sent, unless the list of calls names it, so without an amount it is
  no reason to stop. An amount that it names counts, as today. The same holds for such a line that the program went on after, when it
  is a clean beginning of a record. An opening amount is never taken as "never sent".
- `events.log` of a batch is there but can't be read, or a damaged line of it may be a start line of an unknown song: it is not known which
  songs were sent. The start stops like for a lost record, and after the approval no song without a folder is sent on a guess.
- `events.log` is gone and nothing else shows a start (no `runner.epoch`, no folder of an attempt): a first start.
- The program ended between `runner.epoch` and the first line of the log, before any send: it asks although nothing was sent. The safe side.
- The approval can't be written into `events.log`: the plan is not approved, and the message says how to go on.
- A batch is running and writes the record of a song: no look at that moment calls it lost. One that is really gone meanwhile is named by the
  list of things that need a person; a start says so once no runner is at work.
- The folder of a song can't be listed: each attempt that the log names in it counts at the worst case, and at least one.
- A damaged line of a cost record that names an amount and no reservation may be the one of a missing call: it counts already, and is not
  reported as missing.
- The clock was set back between a call and a decision: the question about a missing call can be asked once too often or not at all.
- A damaged line that can't be a start line, or whose attempt is known from its folder or another line, stops nothing.
- A song whose calls are all booked in the shared record of an earlier version: it needs no own record, only the shared one.
- The decisions about a cost record can't be read: nothing is sent, the message names the decisions file and no amount, and no new record is offered.
- Two windows on one song: the record is damaged while the first one sends, and the second one starts a new record and sends. The first call
  stays counted at its worst case, and the second one keeps its own booking.
- Only a kept copy (`.unreadable-1`) or the damaged lines (`.quarantine`) of a cost record are left: there was one, so it is gone, not new.
- The disk is full, or the program ends, while the first cost record of a song is made: no record is left, and the next send asks nothing.
- The program ends after a song's folder was made and before its record was: the song was not sent, but it counts as sent. The safe side
  for the money.
- An older MidiGenesis that is already installed keeps today's behaviour.

## Requirements *(mandatory)*

Sentences a person sees are marked in Owner texts and wait for the owner's yes.

### Functional Requirements

- **FR-001**: Every guarded file MUST be read as one of four states: never there, readable, unreadable, gone. It is gone when it is
  missing and another record shows an earlier use, or when that cannot be told. Plant F6: a missing file is always a first start →
  `core.guard_file` red.
- **FR-002**: While a guarded file is unreadable or gone, the sends it guards MUST be refused with 0 provider calls and 0 programs
  started, and the file MUST NOT be written, replaced or created. Plants F3, G3 and G35.
- **FR-003**: The refusal MUST name the file's full path, what is wrong and what the person can do. Plant G28.
- **FR-004**: The program MUST go on only when the file can be read again or after the person's decision. The decision MUST be recorded
  before anything changes, and an unreadable file MUST be kept under another name. Plants G34: go on although the decision could not be recorded; G35: delete the
  unreadable file → `core.api_verb_route` red.
- **FR-005**: The Claude Code settings file counts as gone when this window has seen it, when a decision about it is recorded, or when
  the usage log, the proof budget or a recorded call of a song shows an earlier use. Plant G1: ask for none of these →
  `goneWithEarlierRecords` red.
- **FR-006**: "Start with new settings" MUST be offered only while the settings file is unreadable or gone, MUST say on the first press
  what is lost, and MUST act on the second press only (plant G2: act on the first press →
  `startWithNewSettings` red). The new settings MUST keep the lines that show that a proof run was chosen (plant G13: drop them →
  `newSettingsKeepTheProofLines` red).
- **FR-007**: A send through the Claude API MUST look at every cost record: this song's (`route.api.cost_record`), each other song's and
  the shared one of earlier versions (`route.api.limit_unreadable`). A record counts as gone when a recorded call is booked in it or a
  decision about it is recorded. A list of calls that can't be read is such a sign for its song's own record. For the shared record it is one
  only while the song has no record of its own (plants G32: always; G33: never → `core.api_verb_route` red).
  Plant G3: a record that is gone is a first start; plants G6, G7, G8: leave out this song's, the other
  songs', the shared record → `core.api_verb_route` red.
- **FR-008**: While the decisions about a record can't be read, no new record is offered and no amount is named. Plant G29: ask and name an
  amount → `core.api_verb_route` red. A new cost record after a decision MUST replace only the record that the question names. It MUST start with the calls
  booked in it that are still known, each at its cost or, when that is not known, at its worst case, and with no less than the old
  record still shows, also when only its first line is damaged. The calls after an earlier decision MUST be added to the amount that this decision
  booked. Plant G25: forget them → `core.api_verb_route` red. A cost record MUST appear whole or not at all: a full disk or a kill while it
  is made leaves no cost record. Plant G27: make it in place → `core.api_verb_route` red. Plants G4: start at 0; G11: a damaged first line hides the others →
  `core.api_verb_route` red.
- **FR-018**: The question MUST say how many calls can't be read and no longer count, or that it is not known, and point to the Claude
  account. Plant G12: say nothing → `core.api_verb_route` red.
- **FR-009**: A damaged line of a cost record MUST count with any amount it still names, once for each request. When no amount can be
  read, every new reservation MUST be refused until the person decides, unless the line is a write that was cut off (Edge Cases). Plants
  G5: count only reservations, as today; G10: take every line without its end as cut off → `core.budget_journal_faults` red. A record in
  which a recorded call is missing MUST be treated as unreadable. A record that books less than the last decision about it recorded MUST be
  treated as unreadable. Plant G24: accept it → `core.api_verb_route` red. An open call MUST be shown with the state of a booking only when
  the booking names the same request. Plant G26: compare the reservation alone → `core.api_verb_route` red. A call MUST settle only a booking that names the same request. Plant G30:
  settle by the reservation alone → `core.api_verb_route` red. Plant G17: do not look for missing calls → `core.api_verb_route` red.
- **FR-010**, **FR-011**: withdrawn; MG-4776 owns them.
- **FR-012**: A song batch MUST refuse to start on a cap that is not an amount above 0, or on a plan without the cap that the approval
  names (`factory.cap_unreadable`). Plant F1.
- **FR-013**: An attempt folder without a readable record, or whose record names a cost, a state or a limit that can't be read, MUST
  count at the planned worst case (Plant F2) and MUST stop the next start
  (`factory.record_unreadable`, Plant F3) until the person approves the plan again. The approval lists each lost record and covers only
  these. Plant G16: accept a cost that does not read → `core.factory_drills` red. A record without any cost is a route that gives none:
  it counts at the worst case and stops nothing. A song folder that can't be listed MUST count at the worst case for each attempt that
  the log names in it, and at least once. Plant G21: count nothing → `core.factory_drills` red. A record that a runner is just writing MUST NOT
  count as lost (plant G38: one look decides), and a start beside a live runner MUST be refused with `factory.runner_busy` instead of a question
  about lost records (plant G39: ask) → `core.factory_drills` red.
- **FR-019**: A song that `events.log` names as started, but whose attempt folder is gone, MUST count like a lost record (FR-013): sent,
  uncertain, at the planned worst case. An `events.log` that can't be read MUST stop the start in the same way. Plant G9: do not read
  the start lines → `core.factory_drills` red. A damaged start line MUST count in the same way (Edge Cases). Plant G14: pass it over →
  `core.factory_drills` red. A planned request or system text that is missing MUST be taken from the song list again when its sha256 is the
  one in the plan. A changed one stays refused. Plant G15: refuse a missing one → `core.factory_drills` red. If the start line can't be
  written, nothing is sent: MG-4916 does this, and this requirement is recorded only together with it.
- **FR-020**: An `events.log` that is missing while `runner.epoch` or the folder of an attempt is there MUST be treated like one that can't be
  read. A new log MUST begin with a line that says so, and that line keeps the state after later approvals. Plants G18: a first start;
  G22: pass the line over → `core.factory_drills` red.
- **FR-014**: A rerun MUST be refused when it is not known whether a safety check stopped the song, and for every song whose record counts
  as lost (FR-013), also when only its cost doesn't read (`factory.safety_stop_unknown`). No approval lifts this. Plant F4. Plant G23: ask
  only for the safety stop → `core.factory_drills` red. While a start line names no song, or the log is lost or can't be read, every rerun of the plan MUST be
  refused in the same way, and each start line that no known attempt explains MUST count at the planned worst case. Plants G19: allow the
  rerun; G20: count nothing → `core.factory_drills` red.
- **FR-015**: A release MUST count only when it names who released the batch and when (`factory.release_unreadable`). Plant F5.
- **FR-016**: The list of things that need a person MUST name an unreadable release and each lost record that the approval doesn't list yet,
  each with the step that helps. Plants G36: leave out the lost records; G37: leave out the release → `core.factory_drills` red.
- **FR-021**: A batch folder with a sign of an earlier start and without a readable `run.json` MUST refuse to start and name that file
  (`factory.mixed`). Signs: `events.log`, `runner.epoch`, the folder of an attempt. Plants G28: name no file; G31: pass over the folder of an
  attempt → `core.factory_drills` red.
- **FR-017**: Files that can be read MUST be handled and written as today, byte for byte.

### Key Entities

- **Guarded file**: a file whose loss would lift a limit, a consent or an approval.
- **Decision**: one line in `<file>.decisions.jsonl` beside the guarded file: what was decided, about which file, why and when.
- **Kept file**: `<file>.unreadable-N`, the unreadable file under another name.

## Owner texts (each waits for the owner's yes)

- W1: "Claude Code stays off: its settings file <path> is missing, although earlier records show that it was there. Put it back if you
  have a copy. To start with new settings, press Start with new settings in AI settings > Claude Code: your call cap is then gone and the
  call count starts again. Another MidiGenesis window that is still open can bring its higher count back." The last sentence also replaces the one about renaming the file in MG-4793 (T3).
- W2, buttons: "Start with new settings", then "Yes, start with new settings".
- W3, after the first press: "Your call cap and the consents are then gone and the call count starts again. Another MidiGenesis window that is
  still open can bring its higher count back. A file that can't be read is kept under another name. Press the button again to do it."
- W4: "New Claude Code settings saved. Claude Code is off; turn it on above to use it."
- W5: "Claude Code's settings can be read again and are shown now. Nothing was changed." When a second program holds the lock: "Another
  program may be starting new Claude Code settings. Nothing was changed; try again."
- W6: "The Claude API is not used: <the cost record of this song | the cost record of another song | the shared cost record of earlier
  versions> <path> <can't be read (reason) | is missing, although earlier records show that it was there>, so it is not known how much of
  the cost limit is left. Nothing was sent. Put the file back if you have a copy, or start a new cost record in its place: its earlier
  calls that are still known, <amount> USD, then count against the limit<; 1 more call can't be read and no longer counts | ; <n> more
  calls can't be read and no longer count | ; what else was booked can't be read and no longer counts><; check the Claude account for
  it>. The records of the other songs stay as they are." The question under it: "Start a new cost record?", title "Cost record of the
  Claude API". When the folder of all songs can't be listed: "The Claude API is not used: the folder <path> with the cost records of the
  songs can't be read, so it is not known how much of the cost limit is left. Close other programs that may be using it and try again.
  Nothing was sent." When the decisions can't be read, without a question: "The Claude API is not used: the decisions about <the cost record of
  this song | the cost record of another song | the shared cost record of earlier versions>, <path>, can't be read (<reason>), so it is not
  known how much of the cost limit is left. Nothing was sent. Close other programs that may be using this file and try again, put back a copy
  of it, or move it to another folder (earlier costs may then count twice)."
- W7: withdrawn (MG-4776).
- W8, batch, cap: "the cost cap in the plan <path> can't be read (it says <value>). Put back a copy of the file, or set the cap again with
  `factory plan` and --cap-usd-eq N --cell-worst-usd-eq N, then approve the plan again; nothing was sent"; without a cap: "the plan <path>
  holds no cost cap, although the approval beside it names one", then the same ways out.
- W9, batch, record: "cell <n>: the record <path> <…>, so its cost, a limit it met or a safety stop is not known. Put back a copy of the
  file, or check the account and approve the plan again with `factory consent --run DIR --plan-sha256 SHA` to go on without it (in the studio, press Make the plan and then
  Approve this plan on the batch page): a cost
  that can't be read then counts at the planned worst case, and this song is not sent again in this plan; look in <folder> first: if its
  answer came, it is in reply.txt there. If not, check the account for this song, then make a new plan for it if you still need it;
  nothing was sent". For `events.log`: "the list of the started songs <path> <…>, so it is not known which songs were
  sent. <the same ways out> …, and a song without a folder is not sent again in this plan; make a new plan for the songs you still need;
  nothing was sent".
- W10, batch, rerun: "cell <n>: <path> is missing or can't be read, so it is not known whether Claude's safety check stopped this song. It
  is not sent again in this plan. Look in <folder> first: if its answer came, it is in reply.txt there. If not, put back a copy of the file, or
  check the account for this song and then make a new plan for it, with the brief written differently; nothing was sent".
  While the log leaves it open: "cell <n>: the list of the started songs <path> is missing, damaged or can't be read, so it is not known
  whether this song was sent once more and Claude's safety check stopped it. No song is sent again in this plan. Put back a copy of the file,
  or check the account and make a new plan for the songs you still need; nothing was sent".
- W14, batch, a changed request: "cell <n>: the planned request <path> <was changed | can't be read (reason)>, so this batch can't go on. Put
  back a copy of the file, or make a new plan in a new folder for the songs you still need; nothing was sent".
- W15, batch, approval not written: "the approval could not be written into <path>, so the plan is not approved. Close other programs that may
  be using the file, or move it to another folder, and approve again; nothing was sent".
- W16, batch, plan: "the plan <path> <is missing | can't be read>, but songs of this batch may have been sent. Put back a copy of the file, or
  check the account and make a new plan in a new folder only for the songs you still need; nothing was sent".
- W11, batch, release: "the pilot's release <path> <…>, so the rest of the batch is not released. Read the pilot songs and release it again
  with `factory release --run DIR --author NAME`; the old file is kept under another name; nothing was sent".
- W12, batch, next step of a song without its record: "the record of this song is missing or can't be read, so it is not sent again in this plan; look in
  <folder> first: if its answer came, it is in reply.txt there. If not, check the account for this song, then make a new plan for it if you
  still need it".
- W13, batch, last line of a run: "<n> cells are pending, uncertain, refused, failed or incomplete<; rerun them only with `factory rerun`, except
  <k> | ; <k>> without a record: not sent again in this plan; check the account for them, then make a new plan for those you still need".
- Reasons: "it can't be opened", "it is not a file", "it is too large", "it is damaged", "it is damaged: 1 amount can't be read", "it is damaged:
  <n> recorded calls are missing in it" (one: "1 recorded call is missing in it"), "it is damaged: it holds less than the last decision about
  it booked", "an earlier one is lost" (for `events.log`), "it does not
  say how the song ended", "the reason why the song ended does not read", "its cost does not read", "it counts in a way
  that this version doesn't know", "a newer
  version of MidiGenesis wrote it", and for a release "it does not say who released the batch", "it does not say when the batch was
  released".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every case of the tests in which a guarded file is unreadable or gone, 0 calls are sent and 0 bytes of the file change.
- **SC-002**: With 3.40 USD booked and one damaged line, the room under a 5.00 USD limit is 1.60 USD or less, also for a second program.
- **SC-003**: Each of the 45 plants turns its named test red.
- **SC-004**: In 100% of the refusals the person reads the file's path and at least one way out.
- **SC-005**: The existing tests of the batch, the cost record, the Claude API route and Claude Code pass. The older checks that changed are
  all named here.

  Some tests plant what a real run writes and this feature now reads; what they expect is unchanged:
  - the start line of `events.log`, written before each send: `factory_status_live.cmake`, `factory_reply_recovery_check`,
    `factory_reset_wait_check`, `factory_run_check`, `factory_watch_check`, and the case of a kill during a send in `factory_drills_check`;
  - the schema in the attempt's record: `test_factory_panel`;
  - the cost record in which planted calls were booked: the reopen test in `test_api_verb_route` (the shared one of an earlier version), and
    three cases of a damaged list of calls in `api_verb_route_check` (the shared one twice, the song's own once).

  In these older checks the expected result changed:
  - `test_claude_cli_settings_unreadable`, a folder with the name of the settings file: "it can't be opened" and "Close other programs" became
    "it is not a file". The two old texts are now checked with a file that another program holds, on Windows only. Linux and macOS no longer
    check that way out;
  - `test_claude_cli_settings_unreadable`, the file that was renamed away while the window is open: new settings no longer start by
    themselves, only by the person's decision;
  - `cli.factory_deliver` (MG-4777): the index and the print store are compared by their hash before and after, no longer by their text, which
    has other line ends on Windows. The test also removes the index before it copies an older one back.

  Two more tests were adapted, and no older check in them changed:
  - `test_mg4793_unreadable_cli_route`: the check of the question before new settings came with this feature. Its text became "call count
    starts again" (first "starts at 0");
  - `test_claude_cli_other_model` (MG-4774): two cases set the song before they ask for its folder, as the studio does.
- **SC-006**: In every case of the tests in which a batch song was sent and its folder is gone, that song is sent 0 more times.

## Assumptions

- No provider is contacted and no key or song text is shown or recorded. A decision holds a file name, a reason and amounts only.
- Nothing is resent by itself, and no other AI takes over (MG-4793 FR-008 holds for a file that is gone too).
- The approval of a changed model (`model-resolved.json`) is MG-4852. The person's own model limits, the key ring, the proof budget, the
  song budget and the quiet time of the experiment runner are MG-4874. Both use the reader of this feature.
- Two programs that can both read the settings file and overwrite each other's copy: MG-4321.
- FR-009's search for missing calls needs the list of calls. A list that is missing or can't be read stops the send in MG-4776, except when a
  new cost record holds no request yet: the money is right then, but older open requests are no longer shown. This feature
  is recorded only together with it.
- The sentences about open requests in the reopen notice belong to MG-4716, also after a new cost record was started.
- Named limit: when a list of calls can't be read and the person moves it away, as MG-4776's message says, its older calls no longer show that
  the shared cost record of earlier versions existed.
- Named limit: a damaged line with an amount and no reservation explains one missing call, whatever that call's amount is.
- When a cost record, its list of calls, its decisions and its kept copies are gone together, this feature asks no other record (a song's `outcomes.jsonl`
  may still name a call), and it counts as a first start.
  The same holds for a batch folder in which no song folder, no `events.log` and no `runner.epoch` is left.
- The approvals and rights answers of the consent store (R287, row 9): MG-4794.
- A batch song without its record can't be rerun either, because it is not known whether a safety check stopped it (FR-014).
