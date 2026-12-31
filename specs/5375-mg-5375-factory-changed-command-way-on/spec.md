# Feature Specification: The factory names the true way on when the planned command line has changed

**Feature Branch**: `feat/mg-5371-5375`

**Created**: 2026-12-30

**Status**: Draft (read by the coordinator on 2026-12-30; four mends made; built on a branch of its own, which waits for the owner's yes to the texts)

**Input**: MG-5375, taken out of MG-4574. A plan of a song batch keeps a check sum of the command line of every song. When the command line would be another one, nothing is sent; that part is right. What is said then is wrong.
The advice is to approve the plan again, but the old check sum stays in the plan, so the same refusal follows. And after an update of MidiGenesis the run and a new plan in the same folder say that the folder belongs to "another
factory arm label or pool", which isn't the reason. This feature changes words and one count. It adds no send, no resend and no approval, and it loosens no refusal.

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked. The coordinator read them on 2026-12-30, confirmed the first two and mended the rules on what counts as unsent.

- Q: How does a person get a plan with only the unsent songs? → A: The message names their numbers, and the person makes a song list with only those. A new option of `factory plan` that picks them from the old folder would be safer, but it is a new command, so it gets an id of its own. (2026-12-31: that is MG-5386. It joins together with this feature, and the message names its command instead of the song list.)
- Q: Which songs count as "not sent"? → A: Only those for which the program surely never started, in any attempt. A song whose start or answer is uncertain is named apart and isn't in the list, because sending it again could pay twice.
- Q: What if the last attempt was refused before its start, but an earlier one was sent? → A: Then the song was sent. All attempts count, the older ones too, never only the last one.
- Q: What does "no start was recorded" prove? → A: Something only when the records of the run are complete and readable. Otherwise every song that the gap could concern is uncertain.
- Q: What if a run is still going in the folder? → A: Then no list is given, and the message says that the folder is in use. The list is made while no other run can start in the folder.
- Q: Does the list know songs that were sent from another folder? → A: No. It reads one run folder, and it says so each time. The coordinator decided on 2026-12-31 that a sentence is not enough: this feature joins only together with the feature MG-5386 (`factory-plan-unsent-songs`), which blocks the taken songs in the old folder.
- Q: What if nobody can say whether the program started? → A: Then the attempt counts at the worst case and its song isn't in the list. 0 counts only an attempt of which it is known that its program never started (the coordinator, 2026-12-31).
- Q: Are the counts of older run folders made again? → A: No. A record that is already written keeps its count. Only songs refused from now on count 0.
- Q: What if the installed Claude Code lacks an option that the plan has? → A: That never comes to this refusal. The check of the program before each song refuses it earlier with its own code and text (MG-3915, MG-4116). An earlier draft had a requirement for it (FR-008); it was taken out when the code was read again.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The pause says why and what helps (Priority: P1)

A person runs an approved batch. Before a song starts, its command line turns out to be another one than planned. The run pauses. The message names the song, says that nothing was sent now, that approving again doesn't help, and what does.

**Why this priority**: today's advice leads round in a circle.

**Independent Test**: with the stand-in program, change the command line after the approval and read every text of the pause.

**Acceptance Scenarios**:

1. **Given** an approved batch of three songs of which the first was sent, **When** the command line of the second differs, **Then** the run pauses with exit 4, the program isn't started, and the message names song 2, the reason, the way on and the
   unsent songs 2 and 3.
2. **Given** that pause, **When** the state of the run is asked for, or the song's next step is read, **Then** they say the same, and no text advises to approve again.
3. **Given** a song whose start is uncertain, **When** the message is given, **Then** that song isn't among the unsent ones and is named apart.
4. **Given** a song whose first attempt was sent and whose rerun is refused by this check, **When** the message is given, **Then** that song isn't among the unsent ones.
5. **Given** a run whose start log or state is missing, cut off or unreadable, **When** the message is given, **Then** no song that this could concern is among the unsent ones; each is named as uncertain.

---

### User Story 2 - The advice works and sends nothing twice (Priority: P1)

A person does what the message says: `factory plan --unsent-from` into a new run folder (MG-5386), an approval, a run.

**Why this priority**: a wrong step here pays for songs a second time.

**Independent Test**: follow the message word by word with the stand-in program and count its starts.

**Acceptance Scenarios**:

1. **Given** the pause of User Story 1, **When** the advice is followed, **Then** each unsent song is sent once, and the sent song isn't sent again.
2. **Given** the new folder, **When** nobody has approved its plan, **Then** nothing is sent, as for every new plan.
3. **Given** the message, **When** a person reads it, **Then** it also says that from then on the old folder doesn't send these songs any more (MG-5386 closes it for them), and that the new plan must not be approved if songs in it were already sent from another folder.
4. **Given** any message with a list, **When** a person reads it, **Then** it says that only this run folder was looked at and that songs sent from another one can't be seen.

---

### User Story 3 - The old folder names the true reason (Priority: P1)

After an update of MidiGenesis that builds other command lines, a person runs the old batch again, or plans in its folder again. The message says that the command line has changed, and names the way on.

**Why this priority**: this is how the case comes up in daily use: the check of the folder comes before the check of the single song.

**Independent Test**: change the kept check sums of the plan as an older version would have written them; run, rerun and plan in that folder.

**Acceptance Scenarios**:

1. **Given** a planned folder whose command lines alone would now be others, **When** it is run, rerun or planned again, **Then** it is refused as today, nothing is written or sent, and the message says that the command lines have changed and names the way on.
2. **Given** a folder with another arm or another song list, **When** it is run or planned, **Then** today's text and code stay.
3. **Given** a folder with changed command lines and also another arm or song list, **When** it is run or planned, **Then** today's text and code stay, because a new plan is needed anyway.
4. **Given** a folder with changed command lines in which a run is still going, **When** it is run, rerun or planned again, **Then** the message says that the folder is in use and gives no list.

---

### User Story 4 - A song that never started costs nothing (Priority: P2)

A person has set a limit in USD-equivalent. A song that was refused before the program started counts 0, so the run doesn't stop too early.

**Why this priority**: today it counts at the worst case. That is safe, but it takes room from songs that could be made.

**Independent Test**: refuse a song before its start and read the counted sum; do the same with a song whose start is uncertain.

**Acceptance Scenarios**:

1. **Given** a limit and a song refused by the check of the command line, **When** the sum is counted, **Then** this attempt counts 0.
2. **Given** a song whose first attempt was sent and paid and whose second attempt is refused by this check, **When** the sum is counted, **Then** the first attempt keeps its amount and only the second counts 0.
3. **Given** a song that started and then failed (a turn limit, a broken connection), or whose start nobody can tell, **When** the sum is counted and the list is made, **Then** it counts the amount that was reported or else the worst case, and it isn't in the list.
4. **Given** a song whose start is uncertain, or whose record is missing or unreadable, **When** the sum is counted, **Then** it counts at the worst case, as today.

---

### User Story 5 - The person knows what the approval covers (Priority: P2)

Before approving, a person reads whether the check sum of the plan covers the command lines.

**Why this priority**: the guide says that it always does. For song lists without a plan version it doesn't; there the check before each send protects.

**Independent Test**: plan both kinds of song list and read the text before the approval and the guide.

**Acceptance Scenarios**:

1. **Given** a song list without a plan version, **When** it is planned, **Then** the output says that the check sum of the plan leaves the command lines out and that the check before each send covers them.
2. **Given** a song list with plan version 2, **When** it is planned, **Then** the output says that the check sum covers them.
3. **Given** a plan approved before this feature, **When** it is run, **Then** its approval is still valid and its check sum is the same.

### Edge Cases

- All songs were sent and only a rerun is refused: the message says that no song is surely unsent.
- An attempt number is missing between two others, or a song's folder holds something that isn't a known attempt: the song is uncertain.
- The folder was planned and never run: all its songs are unsent. That needs the state "planned" to be readable, because a lost start log looks the same.
- The last run in the folder has no recorded end, or its last line is cut off: every song without a recorded start is uncertain.
- More unsent songs than fit in a line: ranges ("2-4, 7"), never a cut list, because a missing number would be a missing song and an extra one could be paid twice.
- A run with several folders in a fixed order (interleave): the message is about the folder of the refused song; the other folders stay as they are.
- A study: its plan is fixed by a protocol. The message says that a new plan of a study needs its own protocol record, as today for every new study plan.
- A new folder whose songs are refused for the same reason again (the command line has changed once more): its own message lists the songs that are unsent in it, and the next plan is made from that folder in the same way.
- Songs refused before the start for another sure reason (offline, stopped by the person, a usage hold): they never started either, so they count 0 too. Their texts don't change.
- Two jobs at once: the list is made when the run's other songs have ended. A song that then still has no end is uncertain, not unsent.
- Two processes on one folder: the list is made under the lock that every run takes before it sends. If another one holds it, or it can't be read, the message says that the folder is in use and gives no list.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The refusal for a changed command line MUST name the song, MUST say that nothing was sent now and that approving again doesn't help, and MUST name the way on: a new plan with only the unsent songs in a new run folder (with MG-5386: `factory plan --unsent-from`), an
  approval of that plan. It MUST say that from then on the old folder doesn't send these songs any more, and that the new plan must not be approved if some of its songs were already sent from another folder. The message of the pause, the state of the run and the song's next step MUST NOT contradict one another.
- **FR-002**: The message MUST name every song that is surely unsent, and MUST name apart those whose sending is uncertain.
  - A song is unsent only if none of its attempts was ever started or is uncertain. All attempts count, the older ones that a rerun left too. The last attempt alone MUST NOT decide.
  - "No start was recorded" proves something only when the records of the run are complete and readable. If the start log or the state of the run is missing, cut off or unreadable, every song that this could concern MUST be uncertain, never unsent.
  - Each time that a list is given, or that no song is surely unsent, the message MUST say that it knows only this run folder and can't see songs that were sent from another one.
  - The list MUST be made under the lock that a run holds. If another run holds the folder, or that can't be told, the message MUST say that the folder is in use and MUST give no list.
- **FR-003**: When a folder is planned, run or rerun and only its command lines differ from the plan, the refusal MUST say so and MUST name the same way on. Every other difference MUST keep today's text and code.
- **FR-004**: The limit is counted per attempt. An attempt MUST count 0 only when it is known that its program never started. If that isn't known, it MUST count at the worst case, whatever the kind of the failure. Earlier attempts of the same song MUST keep their count. Every attempt whose start isn't surely excluded, and every record that is missing or unreadable, MUST count at the worst case.
- **FR-005**: The output of the plan, the output of the approval and the guide MUST say whether the check sum of this plan covers the command lines.
- **FR-006**: No check sum of an existing plan or approval may change, and every approval given before MUST stay valid.
- **FR-007**: Nothing may be sent, sent again or approved that isn't today. The comparison of the command line right before each start MUST stay, with its code and its exit code.

### Key Entities

- **Planned command line**: its check sum per song, kept in the plan of the folder.
- **Unsent song**: a song of the plan for which no attempt was ever started or is uncertain, over all its attempts: there is none, or each one was surely refused before its start.
- **Uncertain song**: a song that isn't surely sent and isn't surely unsent: a start without a known end, a missing or unreadable record, or a run whose records are incomplete.
- **Sent song**: a song with at least one attempt that surely started and whose end is recorded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every text about a changed command line, 0 advise to approve the same plan again.
- **SC-002**: Following the advice with a batch of three songs, one of them sent, gives exactly two more starts of the stand-in program, one for each unsent song.
- **SC-003**: With a limit, one refused and one uncertain song, the counted sum is one worst case, not two. With a paid first attempt and a refused second one of the same song, the sum is the amount of the first.
- **SC-004**: The check sums and approvals of the plans kept in the tests are the same before and after.
- **SC-006**: Judging a song by its last attempt only is a planted fault that turns a test red.
- **SC-007**: Taking a failure "before sending" as proof that nothing started is a planted fault that turns a test red.
- **SC-005**: For each path that starts the program, the number of starts in the existing tests is the same before and after.

## Assumptions

- Joining: only together with MG-5386 (`factory-plan-unsent-songs`). Without it, a folder still lists its songs as unsent after another folder has sent them.
- The text W1 (guide, about what the approval covers) and every other new text on this path needs the owner's yes before the feature joins.
- No real send is needed to prove any of this; the stand-in program and the mock are enough.
- The studio's Run page shows the same messages and needs no text of its own.
- MG-4574 keeps the check itself. This feature only changes what is said about it, and one count.
