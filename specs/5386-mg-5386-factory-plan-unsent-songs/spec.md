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
- Q: When is the old folder closed, at the plan or at the approval? → A: At the approval, right before it is stored. A plan that nobody approves closes nothing.
- Q: What does the old folder do when some of its songs that a run would send are taken? → A: It refuses the whole start and sends nothing. At the approval every surely unsent song of the plan is taken, so nothing useful is lost.
- Q: Can a person choose fewer songs? → A: Not in this feature. The plan takes all surely unsent songs, or it isn't made.
- Q: What opens a closed song again in the old folder? → A: Nothing. The way on is always forward, from the new folder.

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

---

### Edge Cases

- A run is going in the old folder, or its lock can't be read: planning from it and approving are refused, and nothing is written.
- The song list isn't the one of the old folder: refused, because a song's text could have changed.
- The old and the new folder are the same: refused.
- The old folder is gone or not a run folder when the plan is approved for the first time: refused.
- The note in the old folder is there but can't be read: the old folder sends nothing, and none of its songs counts as surely unsent.
- The new plan is approved again (a new login, a new cap, an older approval): the songs are already noted for this folder, so the approval goes through.
- The new folder becomes an old one itself: planning from it works the same way.
- The new folder is moved after the note was written and before the approval was stored: the approval is refused, because the note names the old place. The message names it.
- The old folder is gone, or the new one was moved, after a first approval was stored: a later approval of the new plan goes through, because the first one proves that the note was written.
- The new folder is lost after the note was written: its songs stay closed in the old folder. The person makes a song list by hand if the songs were never sent.
- The old folder is a study: a new study plan still needs its own protocol record.
- The old folder belongs to an interleave: its songs can be taken into a plain new plan; the other folders of the interleave stay as they are.
- A copy of the old folder made before the approval doesn't know the note. This isn't covered; the guide says not to copy run folders.
- The old folder's runner is taken for dead but still lives: it looks for the note right before each start.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan command MUST take the surely unsent songs of a named old run folder into the plan of a new folder. The songs MUST be exactly those that MG-5375's rule calls surely unsent, over all their attempts and with the same lock. Their numbers, titles, texts and seeds MUST be unchanged. (AC-1)
- **FR-002**: Uncertain songs MUST be named and never taken. Without a surely unsent song no plan MUST be made. (AC-2)
- **FR-003**: An old folder that another run holds, whose lock can't be read, that isn't a run folder, that has another song list, or that is the new folder itself MUST be refused, and nothing MUST be written. (AC-3)
- **FR-004**: Planning MUST send nothing. The new plan MUST need its own approval, and a study its own protocol record. What the plan took over, and from where, MUST be part of what the person approves. (AC-4)
- **FR-005**: Once the note about taken songs is stored in the old folder, that folder MUST refuse to send them, in run, rerun and interleave, and MUST look for the note again right before each start. It MUST NOT list them as unsent. The message MUST name the songs and the new folder. (AC-5)
- **FR-006**: The note MUST be stored in the old folder before the approval of the new plan is stored. If the note can't be stored, the approval MUST be refused. While the note is written no other run MUST be able to start in the old folder. (AC-6)
- **FR-007**: At the approval every taken song MUST still be surely unsent in the old folder, or be noted already for this same new folder, or an earlier stored approval of the new folder MUST show the same taken songs. Otherwise the approval MUST be refused. (AC-6)
- **FR-008**: A program that ends at any point between planning and approval MUST leave no state in which both folders can send a song. (AC-6)
- **FR-009**: A later command on the new folder (run, rerun, plan with another cap, approval) MUST work with the same song list and only with the songs of the plan.
- **FR-010**: The messages of MG-5375 about unsent songs MUST name this command in place of the song list made by hand, and MUST still say that only this run folder was looked at.
- **FR-011**: Plans without this option MUST stay as they are, with the same check sums and approvals. No path that sends is added. (AC-7)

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
- **SC-005**: These planted faults, kept as patches, each turn a test red: a song judged by its last attempt only; the old folder sends a taken song; the approval is stored before the note.

## Assumptions

- The person still has the song list of the old folder.
- No real send is needed; the stand-in program and the mock are enough.
- The studio's Run page has no button for this in this feature. It uses the same approval and the same run, so the closing of the old folder holds there too.
- Withdrawing the approval of the new plan doesn't open the old folder again. The songs can be taken from the new folder into a further plan.
- MG-5375 gives the rule for unsent songs, and both features join together (ruling 578).
