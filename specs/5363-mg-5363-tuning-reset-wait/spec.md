# Feature Specification: A key tuning is not used while another part plays its key (MG-5363)

**Feature Branch**: `feat/mg-5363-tuning-overlap`
**Created**: 2026-12-30
**Status**: Draft
**Input**: MG-5363, a small gap found while reading MG-3916 (`specs/3916-mg-3916-*`, amendment 001). In a version 1 export, when notes of
one part overlap on one key, another part's note that starts before the tuning is restored can sound with the wrong tuning, and no
report names it.

Context: a tuned song has more tuned voices than free MIDI channels. A note without a channel for its bend can then be *tuned by key*: a
message changes the tuning of that key for every channel, and a second message restores it. MG-3916 lets the restoring message wait until
every note of the same part on that key has ended. It also refuses to tune by key when another part plays the key, but it looks only until
the first note's end, not until the restoring message. In between, another part's note can start on a key with a foreign tuning.

Only version 1 exports have the wait: versions 2 and 3 shorten a note that the next note of its key overlaps. Version 1 is kept to
reproduce older files.

## Clarifications

### Session 2026-12-30

Answered with documented, reversible defaults (autonomous run, no owner question).

- Q: Should the note be refused, or should the tuning be restored before the other part's note starts? → A: refused. Restoring earlier would
  change the tuning of the first part's later note while it sounds, which amendment 001 of MG-3916 (point 2) forbids.
- Q: Does the report also name the other part's note? → A: no. After the change that note keeps its own tuning, so there is nothing to name.
- Q: What about a note of the same part that starts during the wait and has a bend of its own? → A: the same rule. It would get the key tuning
  and its bend together, so it would sound wrong and unnamed too (found while planning; scenario 3).
- Q: May the bytes of a version 1 file change? → A: only for a song in which this fault occurs; every other file stays the same (FR-003).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every note out of tune is named (Priority: P1)

A musician writes a tuned song as a version 1 MIDI file. No part changes the tuning of a note of another melodic part, and each note that couldn't
keep its tuning is in the export report.

**Why this priority**: the note sounds wrong and nothing says so.

**Independent Test**: export one song in which another part's note starts during the wait, and read the report and the file.

**Acceptance Scenarios**:

1. **Given** a tuned song without a free channel, in which two notes of one part overlap on one key and another part's note starts on that
   key after the first note's end and before the second note's end, **When** it is exported as version 1, **Then** the file has no key
   tuning for that key, and the report counts both notes of the first part as not kept.
2. **Given** the same song with the other part's note starting after the second note's end, **When** it is exported as version 1, **Then**
   the first note is tuned by key as today, and the report counts one note tuned by key and one not kept.
3. **Given** a tuned song in which a third note of the first part starts on that key during the wait and has a bend of its own, **When** it is
   exported as version 1, **Then** the first two notes are counted as not kept and the file has no key tuning for that key.
4. **Given** a song exported as version 2 or 3, **When** it is exported again after this change, **Then** its file and report are the same
   as before.

### Edge Cases

- The other part's note starts exactly when the tuning is restored: the order at one time isn't fixed between parts, so the note counts as
  sounding with it (the rule that amendment 001 of MG-3916 has for touching notes).
- Three or more notes of the part overlap one after the other on the key: the whole chain up to the last end counts.
- No other part plays the key: nothing changes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export MUST NOT tune a note by key when, from the note's start until the key's tuning is restored, another note
  sounds on that key that is (a) of another part, a note that only touches that time at either end included, or (b) of the same part with a bend of its own.
  A note of a drum part (channel 10) doesn't count as a note of another part: the export doesn't look at drum parts here. That is as before
  this feature and stays so; counting them would also change files without a wait, against FR-003, and needs a feature of its own.
- **FR-002**: A note refused by FR-001 MUST keep its channel's bend and MUST be counted in the part's existing `tuning_gap` / `dropped`
  item. No new kind of item and no new wording is added.
- **FR-003**: When the restoring message doesn't wait (no overlap within the part on that key), the file and the report MUST stay the same
  as before. This covers every version 2 and version 3 export.
- **FR-004**: The test MUST be offline, with no provider call and no spend.

### Key Entities

- **Key tuning**: the changed tuning of one key for all channels, from a note's start until the restoring message.
- **Wait**: the time from the tuned note's end until the restoring message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the song of scenario 1 the report counts 0 notes tuned by key and 2 not kept, and the file has 0 key tuning messages.
  Before the change it was 1 and 1.
- **SC-002**: In the song of scenario 2 the report counts 1 note tuned by key and 1 not kept, before and after the change.
- **SC-003**: In the song of scenario 3 the report counts 0 notes tuned by key and 2 not kept. Before the change it was 1 and 1.
- **SC-004**: All other cases of the MG-3916 test keep their results, including the recorded hash of the song without tuning.

## Assumptions

- Naming the note is enough; finding another way to tune it is out of scope.
- A version 1 file of such a song written since MG-3916 (2026-12-22) gets other bytes when it is written again. That is the correction. Files
  written before that date had no key tuning at all.
- MG-3916's spec isn't edited; this feature narrows its amendment 001, point 1.
