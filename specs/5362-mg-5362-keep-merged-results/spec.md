# Feature Specification: Finished parts are kept when their combined draft can't be saved

**Feature Branch**: `feat/mg-5362-keep-merged-results`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5362 (lost work, found while MG-1237 was read: `C:/GIT/MidiGenesis-tmp/closeout/reads-g22-b.md`, "Older note"). Several parts of a song are
written side by side and then joined into one draft. A whole-song compose keeps only that draft, not the single parts. When the draft can't be saved, the
finished parts are gone, and in one case the compose still counts them as written.

## Clarifications

### Session 2026-12-30

Autonomous run: documented, reversible defaults of the agent, not the owner's approvals.

- Q: Should every part always be stored as a candidate, so that nothing can be lost? → A: No. A whole song has many parts; the list would fill up. Candidates are made only when the
  joined draft isn't stored.
- Q: Does a failed write end the group with an error, although its parts were kept? → A: Yes, as today. The error stays the first one; only the count is added.
- Q: After a moved draft, does the compose go on with the newer draft? → A: No. Later parts were planned on the parts that are not in the draft now. The compose asks nothing more,
  lists what is missing and ends.
- Q: Does the group's report call a part "merged" when the draft moved? → A: Yes, as today: the word says that the parts fit together. The report also says that the draft moved.
  The whole-song compose, which a person reads, must not count it as written.
- Q: Is anything put into the draft again by itself later? → A: No. The person takes a candidate over, or not.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A failed save doesn't cost the finished parts (Priority: P1)

A person composes a whole song. A group of parts is finished, but at that moment the song folder refuses the write of the joined draft. The compose ends
with that error. The finished parts are in the song as candidates, so the person can still look at them and take them over.

**Why this priority**: This is lost work, and with an AI service it would be paid work. A full disk or a locked file is enough to cause it.

**Independent Test**: Make exactly the write of the joined draft fail, then look at the list of candidates in the reopened song.

**Acceptance Scenarios**:

1. **Given** three finished parts and a song folder that refuses only the write of the joined draft, **When** the group ends, **Then** the error is the one of that
   write, all three parts are stored as candidates, and the message says that 3 of 3 were kept.
2. **Given** the same, and one of the three candidates can't be stored either, **When** the group ends, **Then** the other two are stored and the message says 2 of 3.
3. **Given** two parts that fit and a third that is held back because it clashes, **When** storing the third one fails, **Then** the two that fit are stored.
4. **Given** scenario 1, **When** the song is closed and opened again, **Then** the three candidates are listed with their role and their notes.

---

### User Story 2 - A draft that moved doesn't cost the finished parts (Priority: P1)

While parts are being written, somebody changes the draft that they were written for. The joined parts don't go over the newer draft. They are kept as
candidates, and the compose says that they are not in the song.

**Why this priority**: Today such parts are stored nowhere, and the compose counts them as written. A song with a hole is then called complete.

**Independent Test**: Change the draft between the start and the end of one group of parts, then compare the compose's answer with the draft.

**Acceptance Scenarios**:

1. **Given** a draft that is changed while a group of parts is written, **When** the group ends, **Then** each finished part is stored as a candidate, the changed
   draft stays as it is, and no joined draft is made.
2. **Given** the same in a whole-song compose, **When** the compose ends, **Then** those bar ranges are listed as missing with the reason "the draft was changed
   meanwhile", and the song is not called complete.
3. **Given** the same, **When** later groups are still to come, **Then** nothing more is asked of any service, and their bar ranges are listed as not written.
4. **Given** the same, **When** the answer names the draft, **Then** it names the draft as it stands now, with the other change in it.

---

### User Story 3 - A normal compose stays as it is (Priority: P2)

A compose whose drafts are all saved makes the same song and the same list of candidates as before.

**Why this priority**: The compose keeps only its drafts on purpose; a candidate for every part would fill the person's list.

**Independent Test**: Compose the reference song before and after the change and compare the songs, the reports and the number of candidates.

**Acceptance Scenarios**:

1. **Given** a compose without a fault, **When** it ends, **Then** the notes, the report and the number of candidates are the same as before the change.
2. **Given** a run that stores every part as a candidate anyway, **When** the joined draft can't be saved, **Then** no part is stored twice.

### Edge Cases

- The song folder refuses every write: nothing can be kept. The error is the one of the first failed write, and the message says 0 of N.
- The write is reported as failed although it was stored: the parts are then in the draft and in the list. A double is allowed, a loss is not.
- The draft can't be read when the group ends: as a failed save; the parts are kept as candidates first.
- No part of the group is finished and valid: nothing is kept, and the message is as before.
- The parts were joined to a draft equal to the old one: the save is refused as "no change"; there is nothing to lose, but the rule for a failed save still holds.
- The song is open for reading only: nothing can be stored; as the first case.
- The draft moved and the time limit is reached in the same group: both are said, each for its own bar ranges, and the review doesn't run.
- The draft moves during a group in which no part fits (all held back, refused, failed or over a limit): that group doesn't notice it, because there is nothing to join. The next group with a
  fitting part does. When there is none and no review runs, the answer names the version before the move; no part is lost and none is called written.
- The program is killed between the last answer and the write: not covered. The parts exist only in memory until the group ends (see Assumptions).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the joined draft of a group of parts isn't stored, for whatever reason, the program MUST store every finished, valid part of that group that
  has no candidate yet as its own candidate, before it reports the end of the group.
- **FR-002**: One candidate that can't be stored MUST NOT keep the program from trying the others.
- **FR-003**: When a write fails, the error MUST stay the one of the first failed write, and its message MUST end with how many finished parts were kept, out of how
  many (wording W1).
- **FR-004**: When storing a held-back part fails, FR-001 to FR-003 MUST hold for all finished parts of the group, also for those that come after it.
- **FR-005**: When the draft has moved, the program MUST NOT change the moved draft and MUST NOT make a joined draft. The group's report MUST say that the draft moved and
  MUST name the candidate of every finished part.
- **FR-006**: A whole-song compose MUST count such parts as missing with their own reason (wording W2), never as written, and MUST NOT call the song complete.
- **FR-007**: After a moved draft the compose MUST NOT ask for further parts and MUST NOT run its review. The bar ranges not asked for are listed as today's "not written, the
  song stopped before".
- **FR-008**: After a moved draft the compose's answer MUST name the draft in the version that the draft has at the end.
- **FR-009**: Without a failed write and without a moved draft, the song, the reports, their checksums and the stored candidates MUST be the same as before.
- **FR-010**: Nothing is sent, resent or booked because of this feature, and no other service is used.

### Wording that a person sees (waits for the owner's yes)

- **W1**, at the end of the error message: "; N of M finished parts were kept as candidates" (for one finished part: "; 1 of 1 finished part was kept as a candidate" or
  "; 0 of 1 finished part was kept as a candidate"). M counts every finished part of the group, also one that had a candidate before.
- **W2**, the reason of a missing bar range: "finished, but the draft was changed meanwhile; kept as a candidate". In the machine-readable answer: `draft_moved`.

### Key Entities

- **Finished part**: an answer that passed all checks for its bar range. Held-back parts are finished too; refused and invalid answers are not.
- **Joined draft**: the one new draft that holds all fitting parts of a group.
- **Candidate**: a stored part that is not in the song until the person takes it over.
- **Moved draft**: a draft that got a newer version after the group had started from it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every tested failure of exactly one write (the joined draft, a held-back part, each single candidate in turn), the number of finished parts that are found
  after the song is opened again is at least the number of finished parts minus the candidates whose own write failed. With today's program it is 0 in the first case.
- **SC-002**: In every tested compose with a moved draft, 100 % of the parts that are not in the draft are listed as missing, and none of them is counted as written.
- **SC-003**: A compose without a fault gives the same song and report, byte for byte, and the same number of candidates as before.
- **SC-004**: In all tests no request more is made than before, and after a moved draft none at all.

## Assumptions

- Today only the program's own composer uses the whole-song compose; no AI service is asked there. The rule is the same for both.
- In the command line and for an assistant the song is locked for others during a compose, so a moved draft is rare there. A failed write doesn't depend on that lock; how
  often it happens isn't known.
- The realisation experiment (both of its runs) works on a song of its own in memory that nobody else can change. It gets FR-001 to FR-005 through the shared code; nothing of
  its own changes.
- The candidates are found where held-back parts are found today: Edit > Candidate decisions.
- Storing each paid answer as soon as it arrives, so that a killed program loses none, is out of scope. The note on MG-373 already makes it a condition for any paid
  whole-song command (MG-4723, MG-4652).
- MG-4723 stores a part that doesn't fit the joined draft; that code is there and stays. MG-5162 (parts lost when the song moves, no spec folder yet) is the same
  loss as User Story 2; it stays covered by this feature (ruling 561).
