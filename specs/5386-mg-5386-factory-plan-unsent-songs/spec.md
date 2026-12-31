# Feature Specification: factory plan takes the unsent songs of an old run folder itself

**Feature Branch**: `feat/mg-5386` (on top of `feat/mg-5375`)

**Created**: 2026-12-31

**Status**: Draft (allocated by the coordinator on 2026-12-31 with AC-1 to AC-7; joins only together with MG-5375, ruling 578; its texts wait for the owner's yes)

**Input**: MG-5386. When the planned command line of a song batch has changed, MG-5375 names the unsent songs, and the person makes the new song list by hand. A wrong number there is a song that is missing or paid for twice. And nothing keeps the old folder from sending the same songs later.
This feature lets the plan command take the surely unsent songs of an old run folder into a new plan, and it closes the old folder for these songs before the new approval counts.

## Clarifications

### Session 2026-12-31

Answered by the building agent with the default that is safest for money and easiest to change back; no person was asked.

- Q: Does the person need a new song list file? → A: No. The new folder is planned and run with the same song list; the plan itself holds which of its songs belong to it. So no text is copied, and no number is typed.
- Q: When is the old folder closed, at the plan or at the approval? → A: At the approval, right before it is stored. A plan that nobody approves closes nothing. An approval that is refused for a reason closes nothing either. One that fails or breaks off after the note was written (the old approval can't be moved, the copy can't be written) leaves the songs closed in both folders until it is given again, and its message says so.
- Q: What does the old folder do when some of its songs that a run would send are taken? → A: It refuses the whole start and sends nothing. At the approval every surely unsent song of the plan is taken, so nothing useful is lost.
- Q: Can a person choose fewer songs? → A: Not in this feature. The plan takes all surely unsent songs, or it isn't made.
- Q: What opens a closed song again in the old folder? → A: No command. The way on is always forward, from the new folder. Only somebody who deletes the note and its copy by hand opens the old folder; the new one then sends nothing until its plan is approved again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The new plan takes the unsent songs itself (Priority: P1)

A person's batch can't go on in its folder. They plan again with the same song list and name the old run folder. The new plan holds exactly the songs that were surely never sent, with their texts unchanged.

**Why this priority**: it replaces the step in which a person copies numbers by hand.

**Independent Test**: a folder with one sent, one uncertain and two unsent songs; plan from it and read the songs of the new plan.

**Acceptance Scenarios**:

1. **Given** an old folder with sent, uncertain and unsent songs, **When** a new folder is planned from it, **Then** the new plan holds exactly the unsent songs with the same numbers, titles, texts and seeds, and the output names them and the uncertain ones.
2. **Given** a song whose first attempt was sent and whose last attempt was refused before its start, **When** the plan is made, **Then** the song isn't in it.
3. **Given** an old folder without a surely unsent song, **When** a plan is made from it, **Then** no plan is made, and the message says why.
4. **Given** the new plan, **When** the batch is run with the same song list, **Then** only the songs of the plan are sent, and only after its own approval.

---

### User Story 2 - The old folder no longer sends these songs (Priority: P1)

After the approval of the new plan, somebody starts the old folder again, by habit or from a script. It refuses to send the songs that were taken over and says where they are now.

**Why this priority**: without it a person pays twice, and no message can prevent that.

**Independent Test**: approve the new plan; then run, rerun and interleave the old folder and count the starts of the stand-in program.

**Acceptance Scenarios**:

1. **Given** an approved new plan, **When** the old folder is run, a taken song is rerun there, or the folder is part of an interleave, **Then** nothing is sent, the exit code isn't 0, and the message names the songs and the new folder.
2. **Given** an approved new plan, **When** the old folder's unsent songs are asked for, **Then** the taken songs aren't among them; they are named apart with the new folder.
3. **Given** a song of the old folder that was not taken (sent or uncertain), **When** a person reruns it there, **Then** today's rules hold.
4. **Given** two new plans from the same old folder, **When** the first is approved, **Then** the approval of the second is refused, because its songs are taken.

---

### User Story 3 - No moment in which both folders can send a song (Priority: P1)

The computer stops while the approval is being stored. Whatever was written by then, at most one of the two folders can send each song.

**Why this priority**: this is the case that nobody tries by hand and that costs money.

**Independent Test**: end the program before the first step, between the two steps and after the second; after each, start both folders, the old one first and then the new one first, and count the starts per song.

**Acceptance Scenarios**:

1. **Given** the program ends before the old folder is closed, **When** both folders are started, **Then** only the old one can send, because the new plan isn't approved.
2. **Given** the program ends after the old folder is closed and before the approval is stored, **When** both folders are started, **Then** neither sends, and approving the new plan again brings its songs back into reach.
3. **Given** the program ends after the approval is stored, **When** both folders are started, **Then** only the new one sends.
4. **Given** the old folder sent one of the songs after the new plan was made and before it is approved, **When** the new plan is approved, **Then** the approval is refused and names the song.
5. **Given** the note can't be written into the old folder, **When** the new plan is approved, **Then** the approval is refused, and nothing is approved.
6. **Given** an approved new plan, before its first song or between two songs, **When** it is planned with another cap, **Then** nothing is sent until it is approved again, the approval goes through, the old folder still refuses these songs, and each song is started once in all. (FR-009)

---

### Edge Cases

- A run is going in the old folder, or its lock can't be read: planning from it and approving are refused, and nothing is written.
- The song list isn't the one of the old folder: refused, because a song's text could have changed.
- The old and the new folder are the same: refused.
- The old folder is gone or not a run folder when the plan is approved for the first time: refused.
- The note in the old folder is there but can't be read: the old folder sends nothing, and none of its songs counts as surely unsent.
- The new plan is approved again (a new login, a new cap, an older approval): the old folder is looked at again. When all is in place nothing changes there, and an approval that a person gave the old folder in the meantime stays.
- The new folder becomes an old one itself: planning from it works the same way.
- The new folder is moved after the note was written and before the approval was stored: its run id is the noted one and nothing lies in the noted place any more, so the approval goes through, and the note then names the new place.
- The old folder is gone after a first approval was stored: the new folder sends nothing and says why. After another approval, with the old folder still gone, it goes on.
- The new folder is lost after the note was written: its songs stay closed in the old folder. The refusal says that the folder isn't there any more, or that its plan was never approved, if that is so. The person makes a song list by hand if the songs were never sent.
- The old folder is a study: a new study plan still needs its own protocol record.
- The old folder belongs to an interleave: its songs can be taken into a plain new plan; from then on that interleave is refused as a whole before its first start, because its order holds taken songs. The other folders themselves stay as they are and can be run alone or in a new interleave.
- The new folder is planned alone. An interleave with it is refused before anything is written or sent, as for every folder that was planned outside that interleave.
- A copy of the old folder made before the approval isn't covered: it holds the old approval and no note. A copy of the approved new folder in another place sends nothing, because the approval names the place where it was given, and it can't be approved while the first one is there. An approved run folder that took nothing over can be copied and sent twice as before this feature (an entry of its own in the ledger).
- Limit, a song can be paid twice: a copy of the new folder can be approved once the first one is gone or was moved. The copy doesn't know which songs the first one sent after the copying, so it sends them again. When the old folder is gone too, the moved first folder and the copy can both be approved.
- Limit, a song can be paid twice: a backup of the new folder is put back in its own place on the day of the approval. The place is right and the approval still holds, but the backup doesn't know the songs that were sent after it was made. The same goes for a copy in the same place on another computer that has the old folder there too. Every run folder has this limit today.
- Limit, a song can be paid twice: the old folder is approved and run with an older program. It sends songs that the new folder has sent already.
- Limit, nothing is paid twice, but the songs stay unsent: the new folder's approval is lost after the old folder is gone. A first approval needs the old folder, so these songs can't be sent from the new folder any more, until the old folder is back.
- The new plan gets another cap (`factory plan --cap-usd-eq`): its check sum changes, so it needs another approval. The old folder's note knows the new folder by its run id and place; at that approval its entry gets the new check sum. Another folder in the same place has another run id and is refused, also when both were planned in the same second.
- The new folder was approved in a second place, and a copy is put back into the first one: the old folder's note names the second place, so the copy sends nothing, also when the second one is gone.
- The new folder was moved after its approval: it sends nothing until its plan is approved again in the new place.
- The note was deleted: its copy shows that there was one, so the old folder sends nothing. When both are gone, the old folder can't know; it has lost its approval too, and the new folder sends nothing until its plan is approved again.
- A MidiGenesis from before this feature doesn't know the note. It finds no approval in the old folder and refuses. A new approval of the old folder is stored under a name that it doesn't read. Only if a person approves the old folder with that older program does it send; the new folder then refuses every song that was started there.
- An uncertain song without an attempt can't be sent from the old folder any more: a run is refused because of the taken songs, and a rerun needs an attempt. The person looks at their account first.
- The old folder can only be read: an approval that has nothing to change there goes through.
- The disk of the old folder can't rename without replacing: its approval is copied, the copy is compared, and then the old one is removed.
- The old folder started a taken song all the same: the song is shown as sent with its answer, or as uncertain, and the new plan isn't approved again.
- Another run folder lies in the place of the old one: the plan's check sum or the run id differs, so the approval is refused. Limit: two old folders with the same check sum (same arm, song list, cap and options) can't be told apart when an older program planned them in the same second. When they have no readable run id, they can never be told apart, whenever they were planned. Then only one of them is closed, and the other can send the same songs again, so they are paid twice.
- A plan with mock answers takes nothing from a plan that really sends.
- The old folder's runner is taken for dead but still lives: it looks for the note right before each start. A start in the moment between the last reading of its records and the writing of the note isn't covered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan command MUST take the surely unsent songs of a named old run folder into the plan of a new folder. The songs MUST be exactly those that MG-5375's rule calls surely unsent, over all their attempts and with the same lock. Their numbers, titles, texts and seeds MUST be unchanged. (AC-1)
- **FR-002**: Uncertain songs MUST be named and never taken. Without a surely unsent song no plan MUST be made. (AC-2)
- **FR-003**: An old folder that another run holds, whose lock can't be read, that isn't a run folder, that has another song list, or that is the new folder itself MUST be refused, and nothing MUST be written. (AC-3)
- **FR-004**: Planning MUST send nothing. The new plan MUST need its own approval, and a study its own protocol record. What the plan took over, and from where, MUST be part of what the person approves. (AC-4)
- **FR-005**: Once the note about taken songs is stored in the old folder, that folder MUST refuse to send them, in run, rerun and interleave, and MUST look for the note again right before each start. It MUST NOT list them as unsent. The message MUST name the songs and the new folder. (AC-5)
- **FR-006**: The note MUST be stored in the old folder before the approval of the new plan is stored. If the note can't be stored, the approval MUST be refused. While the note is written no other run MUST be able to start in the old folder. (AC-6)
- **FR-007**: At the approval every taken song MUST still be surely unsent in the old folder, or be noted already for this same new folder and not started in the old one. Otherwise the approval MUST be refused. Only after an earlier approval of the same plan MAY the old folder be gone. (AC-6)
- **FR-008**: A program that ends at any point between planning and approval MUST leave no state in which both folders can send a song. (AC-6)
- **FR-009**: A later command on the new folder (run, rerun, plan with another cap, approval) MUST work with the same song list and only with the songs of the plan.
- **FR-010**: The messages of MG-5375 about unsent songs MUST name this command in place of the song list made by hand, and MUST still say that only this run folder was looked at.
- **FR-011**: Plans without this option MUST stay as they are, with the same check sums and approvals. No path that sends is added. (AC-7)
- **FR-012**: The note MUST be built from the one reading that was checked. A note that can't be read MUST refuse the approval and MUST NOT be replaced. A copy of it MUST be kept beside it, so that a person can put it back. (Scenario: **Given** a damaged note, **When** the new plan is approved, **Then** the approval is refused and the file keeps its bytes.)
- **FR-013**: The approval MUST also withdraw the old folder's approval, kept there under another name, before the new one is stored. While the note or its copy is there, an approval of the old folder MUST be stored under a name that older programs don't read. (Scenario: **Given** a taken-over folder that is approved again, **When** a program from before this feature runs it, **Then** it finds no approval.)
- **FR-014**: Each approval of the new plan MUST look at the old folder again. It MUST write there only what changes. The approval MUST name the place of the new folder, and of the old one through the plan; when the new folder lies elsewhere, or the old one isn't there and wasn't gone at the approval, nothing MUST be sent until the plan is approved again. Before its first start and before each further one the new folder MUST check that the old one, if it exists, still names this plan and hasn't started the song itself. Otherwise it MUST stop and say so (`factory.take_over_lost`). (Scenario: **Given** an approved new folder, **When** it is copied, moved, or the old one is moved or its note deleted, **Then** a run sends nothing and says why.)
- **FR-015**: At a first approval the old folder's plan check sum, and its run id when the plan holds one, MUST be the planned ones, not only the song list's. (Scenario: **Given** another run folder in the old place, **When** the new plan is approved, **Then** the approval is refused.)
- **FR-016**: A plan with mock answers MUST NOT take songs from a plan that really sends.
- **FR-017**: The plan's output, the guide and this spec MUST state the limits in the same words: "Only the old run folder was looked at; songs that were sent from another one can't be seen here. Don't copy run folders or put a backup of one back: a copy of the old or the new folder can send the same songs again, and you pay twice. Don't lose the new folder: the old one never sends these songs again. End every run of the old folder first, also one that hangs: it could still send its next song. Don't approve or run the old folder with a MidiGenesis from before this command: it doesn't know which songs were taken."

### Key Entities

- **Old folder**: a run folder with songs that were surely never sent and that can't or shan't go on.
- **New plan**: a plan in a new folder that names the old folder, the old plan's check sum and the songs taken.
- **Note about taken songs**: kept in the old folder: which songs, by which new folder, when.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In a batch with sent, uncertain and unsent songs, the new plan holds 100% of the surely unsent songs and none of the others.
- **SC-002**: Over all tested stops and both orders of starting the folders, each song is started at most once in all.
- **SC-003**: After the approval, run, rerun and interleave of the old folder start none of the taken songs.
- **SC-004**: The check sums and approvals of the plans kept in the tests are the same before and after.
- **SC-005**: Each planted fault in the table of [quickstart.md](quickstart.md) takes out one rule alone and turns the named test red.

## Assumptions

- The person still has the song list of the old folder.
- No real send is needed; the stand-in program and the mock are enough.
- The studio's Run page has no button for this in this feature. It uses the same approval and the same run, so the closing of the old folder holds there too.
- Withdrawing the approval of the new plan doesn't open the old folder again. The songs can be taken from the new folder into a further plan.
- MG-5375 gives the rule for unsent songs, and both features join together (ruling 578).
