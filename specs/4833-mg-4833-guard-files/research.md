# Research: files that guard money or an approval

## R1 One reader, or a check in each place
- **Decision**: one reader with two questions that the caller answers: "do other records show an earlier use?" and "what is wrong with this text?".
- **Rationale**: the same mistake (a read error taken for "nothing there") was found in eight places.
- **Alternatives considered**: a common format with a checksum: it would change every file and not help with a file that is gone.

## R2 What shows an earlier use
- **Decision**: records that the program writes anyway: the call lists, the usage log, the proof budget, the approval, the decisions.
- **Rationale**: a new marker file could be lost together with the guarded file, and older installations have none.
- **Limit**: when all of them are gone together, it is a first start (spec, Assumptions).

## R3 Damaged amounts in the cost record
- **Decision**: read event, id, pot and amount from the damaged line when they are still there. Count an amount once for each request:
  a request that another good line reserves is held at its worst case already. Without any readable amount, no new reservation.
- **Rationale**: before, only a reservation without an id conflict was counted, so a damaged charge or opening vanished from the sum.
- **A torn last line** was never followed by a send, because the send waits for its line on the disk. So it does not stop everything.
- **In the middle of the file** only a clean beginning of a record is taken as such a line. Zero bytes, or the end of a record without
  its beginning, can be a line that a send did follow; they are an unknown amount. An opening amount is never taken as cut off.
- **A damaged first line** hides only itself: the lines after it are still read for the sum.
- **Alternatives considered**: refuse at any damaged line: one damaged settle line, whose reservation is good, would stop the person for nothing.

## R4 What a new cost record starts with
- **Decision**: the larger of two sums: what the old record still shows, and the recorded calls that are booked in this one record, at their
  cost or worst case. An earlier decision about the same record counts as a third source, with the amount that it booked;
  when that is more than the call list shows, the question says that something can't be read.
- **Rationale**: both sources can miss calls; the larger one never books less than either. What neither can show is named in the question, with its number.
- **Alternatives considered**: book the missing calls at the largest worst case: a guess, which ruling 294 forbids.

## R5 The person's decision
- **Decision**: a button pressed twice for the settings; a question with No as the default for the cost record; `factory consent`,
  `factory plan` and `factory release` for a batch.
- **Rationale**: these are the places where the person already gives a limit or an approval.
- **Alternatives considered**: a new command for each file: more to learn, and easy to script past the person.

## R6 Two programs
- **Decision**: a new cost record is started under a lock named after the file, and the file is looked at again inside it. A record is
  created only if none is there. After the look, a send opens the record and does not create one when calls are recorded.
- New settings for Claude Code are started under a lock of the same kind.

## R7 One cost record for each song (MG-4716)
- **Decision**: a send looks at all of them, and the person decides about one record at a time.
- **Rationale**: the cost limit goes over all songs, so a missing record of another song hides spending in the same way as this song's.
- **Alternatives considered**: one decision that resets every record: it would drop amounts that can still be read.

## R8 A batch song without its folder
- **Decision**: the start lines of `events.log` are the second witness. The program writes one before each send.
- **Rationale**: the log lies beside the song folders, so it survives when they are deleted.
- **A damaged start line**: when it still names its song, that song counts as sent. When it doesn't, the start lines are counted against
  the attempts that a folder or another line shows. If one start line is left over, any song without a trace may be the one, so none of
  them is sent. A cut-off line that can't be a start line, and a damaged line whose attempt is known, stop nothing.
- **Alternatives considered**: stop at every damaged line: a computer crash in the middle of another event would end the plan.

## R9 A lost log (ruling 349)
- **Decision**: `runner.epoch` and the attempt folders are the witnesses of the log. The first line that is written after the loss says so.
- **Rationale**: the approval itself writes into the log. Without that line, the new log would look whole at the next start.
- **Alternatives considered**: keep the loss in the approval only: each approval replaces the one before, and approvals end after a day.

## R10 A cost record that lost its last lines
- **Decision**: compare the reservations that the list of calls names with those in the record. The list is read first, so a call that
  another window books meanwhile is never taken for a missing one.
- **Rationale**: the reservation is on the disk before the line in the list. The cut record reads as whole, so only the list can tell.
- **Alternatives considered**: compare the sums: a call that ended without a charge would give a false alarm.

## R11 Planned requests
- **Decision**: the song list gives the text again, because its sha256 is part of the approved plan. Files are checked only for the songs that
  are sent now, after the records.
- **Rationale**: otherwise one lost folder ends the whole plan, and the person can't even read the plan again.
