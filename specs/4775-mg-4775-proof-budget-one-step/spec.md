# Feature Specification: The last proof send can't be taken twice, and a cut-off line doesn't stop all proof sends

**Feature Branch**: `feat/mg-4774-4777-shared-logs`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4775, from research sweep H, finding H1. The lead confirmed it in the code of main.

## Overview

A proof run is a small, fixed number of Claude Code sends that show that a route works: 4 for D, 6 for B, 4 for E and 10 for C, 24 in all. The studio books each proof send in one record before the send starts. The record is shared by all projects and all windows. It was meant never to be reset.

Three things go wrong today:

1. The studio looks at the record, decides that a send is still free, and books it in a separate step. Two windows can both see the last free send and both take it. The limit is then passed.
2. If the computer stops while a line is being written, half a line stays at the end. From then on the studio refuses every proof send, in every project, for good. It doesn't say what is wrong or what to do.
3. When the record is deleted, choosing a proof run again makes an empty one, and all 24 sends are free again. An older copy of the record gives sends back too.

## Clarifications

### Session 2026-12-25

The build agent took the recommended answer for each question, as a default that can be changed.

- Q: In which proof's share does a cut-off line count when its proof letter can still be read? → A: In every share. Half a line proves nothing, and this is the highest value it can stand for.
- Q: Does a cut-off line keep counting once later lines follow it? → A: Yes, always. It never becomes free, and it never blocks.
- Q: May the studio offer to repair or replace a damaged record? → A: No. It names the file and the line and says that the person can put back the whole file, and that sends outside a proof run still work.
- Q: How does the studio notice that the record was deleted or replaced by an older copy? → A (lead's decision): It keeps a count in a second file beside its settings: that the record was made, and the highest number of sends it held. A missing record, or one with fewer sends, refuses. If both files are gone, the settings log still says that a proof run was chosen.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Two windows can't both take the last send (Priority: P1)

A person has two studio windows open on the same proof run, with one send left. They press Send in both.

**Why this priority**: the limit protects the person's plan. It must hold with any number of windows.

**Independent Test**: two programs book the last free send at the same moment, 20 times. Each time exactly one booking is in the record.

**Acceptance Scenarios**:

1. **Given** proof D has 3 of its 4 sends booked, **When** two programs book a send at the same moment, **Then** one succeeds, the other is refused as "spent", and the record holds 4 sends for D.
2. **Given** 23 of the 24 sends are booked and proof C has room, **When** two programs book at the same moment, **Then** exactly one succeeds.
3. **Given** a booking is refused, **When** the person looks at the result, **Then** no send was started and no call was counted.

---

### User Story 2 - A cut-off line counts as a used send and doesn't stop the rest (Priority: P1)

The computer stopped while a proof send was being booked. The person starts the studio again and wants to go on with the proof run.

**Why this priority**: today one half line ends all proof runs for good.

**Independent Test**: put the first half of a booking line at the end of a record, then read it and book the next send.

**Acceptance Scenarios**:

1. **Given** proof D has 1 whole booking and then a cut-off line, **When** the person looks at the calls left, **Then** 2 are left for D: the cut-off line counts as used.
2. **Given** the same record, **When** the person sends, **Then** the send is booked on a line of its own, and the cut-off line stays as it was.
3. **Given** that later booking, **When** the record is read again, **Then** the cut-off line still counts as one used send and proof sends go on until the limit.
4. **Given** 23 whole bookings and a cut-off line, **When** the person sends, **Then** the send is refused as spent. The cut-off line is never treated as a free send.

---

### User Story 3 - Other damage refuses and says what to do (Priority: P2)

A line of the record holds something that isn't a booking, for example after a disk fault.

**Why this priority**: the studio can't know how many sends such a line stands for, so it must not send. The person needs to know why.

**Independent Test**: put a foreign line in the middle of a record and send.

**Acceptance Scenarios**:

1. **Given** line 2 of the record isn't a booking and isn't the start of one, **When** the person sends in a proof run, **Then** nothing is sent, and the message names the file, line 2, and what the person can do.
2. **Given** the same record, **When** the person opens the preview, **Then** it doesn't promise a number of proof sends that are left.
3. **Given** the same record, **When** the person turns the proof run off, **Then** normal sends work as before.

### User Story 4 - Deleting the record gives no sends back (Priority: P1)

The record was deleted, or an older copy was put in its place.

**Why this priority**: without this, the limit can be reset by accident or on purpose.

**Independent Test**: book sends, delete the record, set the proof run to none and choose it again.

**Acceptance Scenarios**:

1. **Given** a record with booked sends that was deleted, **When** the person sets the proof run to none and chooses one again, **Then** the choice is refused, no record is made, and the message names the file.
2. **Given** a record that held 7 sends, **When** a copy with 5 sends is put in its place, **Then** proof sends are refused, and the message gives both numbers.
3. **Given** the whole record is put back, **When** the person sends, **Then** proof sends go on up to the limit.

### Edge Cases

- The half line ends in empty bytes that a disk fault left, or holds only such bytes: it counts as a cut-off line.
- The last line is whole but has no line end: it's a normal booking and counts once, for its own proof.
- A cut-off line that shows its proof letter still counts in every proof's share: the studio doesn't guess from half a line.
- A whole booking glued to a half line, as older versions could write: not a booking and not the start of one, so it refuses with the line number.
- The record is missing: proof sends are refused. It's made only when a proof run is chosen for the first time.
- A record of an older version has no count yet: the count is made at the next choice of a proof run or the next booking.
- The studio stops between a booking and its count: the count is one too low until the next booking. An older copy that lacks only that last send isn't noticed.
- The count file is damaged: the lines that can be read count, and its being there still says that the record was made.
- Another program holds the record for longer than 10 seconds: the send is refused and nothing is booked.
- An older version of the studio books at the same time: it doesn't know the lock, so the two can pass the limit together, as today. This ends when the older version is closed.
- The booking is saved but the call counter can't be: nothing starts, and the booking counts as used.
- The person changes another setting, such as the call cap, in the same step as a refused proof run: none of it is saved, and the settings log stays as it was.
- The booking can't be written in full: the send is refused. What reached the record counts as used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Reading the record, checking the proof's share and the total, and booking the send MUST be one step under one lock that all windows share.
- **FR-002**: The step MUST refuse when the proof's share or the total of 24 is used up. The send MUST NOT start and MUST NOT be counted.
- **FR-003**: A line that is the start of a booking line but not a whole one MUST count as one used send in the total and in the share of every proof, wherever it stands in the record.
- **FR-004**: A cut-off line MUST NOT stop later proof sends while there is room under the limits.
- **FR-005**: A booking after a cut-off line MUST start on a line of its own. The cut-off line MUST NOT be changed, removed or repaired.
- **FR-006**: Any other line that isn't a booking MUST refuse proof sends. The message MUST name the file and the line and say what the person can do. It MUST NOT point to a way around the limit.
- **FR-007**: The preview MUST NOT show a number of free proof sends when the record can't be read; it MUST say that the record can't be read.
- **FR-008**: No limit may be raised and no used send may be given back. There MUST be no reset: a record that was made and is missing MUST refuse, also when a proof run is chosen again, and MUST NOT be made anew. A record with fewer sends than were counted MUST refuse.
- **FR-009**: The bytes of a normal booking line MUST stay as they are, and records written before MUST read as before.
- **FR-010**: The proof D report MUST count a cut-off line as a used send and MUST show how many such lines the record holds. It MUST NOT say that D's share was passed because of a cut-off line alone.
- **FR-011**: The check before the send and the check in the booking step MUST use the same rule, so they can't disagree about one record.

### Key Entities

- **Proof record**: one line per booked proof send, shared by all projects and windows.
- **Booking**: the proof, the project, the call number and the time of one send.
- **Cut-off line**: the start of a booking line whose rest was never written.
- **Share**: the sends one proof may use; the shares add up to the total of 24.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 20 out of 20 races for the last send, exactly one send is booked.
- **SC-002**: For every possible cut of a booking line, from its first character to the last but one, the record can be read, exactly one used send is added in the total and in each share, and the next booking can be read back.
- **SC-003**: With other damage, 0 sends start and the message names the right line in every tested case.
- **SC-004**: A normal booking has the same bytes as before this feature.

- **SC-005**: After the record was deleted, or replaced by an older copy, 0 proof sends start in every tested case, also after a restart and after choosing the proof run again.

## Assumptions

- "Highest reserved value" of a cut-off booking is one send in every share, since a booking always stands for exactly one send.
- The person can put back a whole copy of the record, or go on without a proof run. The studio offers no repair.
- Known limit: a person who deletes the count and puts an older copy of the record, or an empty file, in its place gets sends back, because a record without a count is taken as one of an older version. The same holds for deleting the record, the count and the settings together. The studio keeps nothing outside its own folder on this computer.
- The proof report of the command line reads the record without the count, so it can show the smaller number of an older copy. It only reports and sends nothing.
- The shared step of MG-4774 is there.
- Captured sends on the test program never touch the record, as today.
- Refusing in another window happens at the booking step; a preview that is already open may still show the older number.
- No connection, provider or secret is involved.
