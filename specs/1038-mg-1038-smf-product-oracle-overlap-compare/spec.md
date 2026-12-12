# Feature Specification: SMF product/oracle overlap compare and program-change rule

**Feature Branch**: `round8/mg-1037-1041-smf` (group G9; spec folder `specs/1038-mg-1038-smf-product-oracle-overlap-compare`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1038 (Round 8, handle F11-2, group G9, wave 2). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F11-AC03 and R8F11-AC06 (round8-master-plan.md
section 6). Predecessor MG-1037 (oracle note tuples, refusal offsets and byte fixtures under
`tests/oracles/fileformat/contract/`). Shared-file order S12 (allocation draft section 3): MG-1025 (I/O helpers in
`src/midi/smf.cpp`) lands before this feature's edit of the same file. Fold S-1 (fold register): the product-side
compare of the note-tuple layer belongs here.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default.

- Q: How are product notes matched with oracle tuples when the product splits a file track by channel and renumbers
  tracks? → A: As multisets of (track name, pitch, onset at 480, duration at 480, velocity); product track order and
  ids are ignored; programs are compared per track name.
- Q: Which events count as declared support for export and import? → A: Notes, program change, control change (all
  controllers), pitch bend, channel pressure and poly pressure; SysEx and other meta events are not preserved and are
  reported by the existing warnings `import.sysex_dropped` and `import.meta_unsupported` (explicit, not silent).
- Q: What happens when the product and the oracle disagree on whether a file is valid (for example format 2, accepted
  by the oracle and refused by the product)? → A: The offset table lists such pairs with the reason; they are allowed
  differences, not failures, and are named in the test log.
- Q: Which offset does the product give for limit refusals (file too large, too many tracks or events, tick or meta
  limits)? → A: The offset of the byte where the limit was crossed (0 for the file-size limit, 10 for the track count,
  the event's first byte for event and tick limits, the length byte for meta and SysEx limits).
- Q: What planted wrong values prove each check can fail? → A: One per check: overlap new end 240 instead of 239,
  a missing report line, an import velocity 100 for the 90 note, a program change on the drum track, a product offset
  off by one.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same-pitch overlaps never vanish on export (Priority: P1)

A producer exports a song in which one track holds two notes of the same pitch that overlap (a held note restruck
before it ends). The exported file must still hold both notes, in a documented form, and the product must say what it
changed. An independent reader checks the file.

**Why this priority**: R8F11-AC03; a silently lost or merged note is the worst export defect.

**Independent Test**: Export the overlap fixtures with the current export version; the independent oracle's note list
equals the hand-written "after" list, and the product's rewrite report names every rewrite.

**Acceptance Scenarios**:

1. **Given** a track with note A (pitch 60, start 0, length 480) and note B (pitch 60, start 240, length 480),
   **When** it is exported, **Then** the oracle reads two notes: A from 0 to 239 and B from 240 to 720, and the
   product report holds one line naming track, pitch, A's old end 480, new end 239 and B's start 240.
2. **Given** a unison double (two pitch-60 notes both starting at 0; the first stored note length 480, the second 240;
   notes are ordered by start, pitch and stored id), **When** it is exported, **Then** both notes are present: the
   first from 0 to 1 (one tick), the second restarting at 2 and ending at its own end 240; the report names the moved
   start (2 instead of 0), and the note count is unchanged.
3. **Given** a track with no same-pitch overlap, **When** it is exported, **Then** the report is empty and the oracle
   note list equals the stored notes exactly.
4. **Given** the "before" and "after" note lists of each overlap case, **When** the check runs, **Then** both lists
   and the rule text are printed in the test log (evidence).

---

### User Story 2 - Import agrees with the independent reader (Priority: P1)

The product reads a file a host wrote; its notes must match what the independent oracle reads from the same bytes:
velocity-0 note-ons end notes, same-key notes pair first in first out, an unmatched note-off is warned and dropped, a
note without an off is closed at the end of the track with a warning.

**Why this priority**: fold S-1 (product-side compare); R8F11-AC03 negatives (unmatched off, ambiguous conversion).

**Independent Test**: Import MG-1037's fixtures with the product; the product notes (pitch, start, length, velocity at
the file's own division converted to 480 by the same exact rule) equal the oracle tuples, and each expected warning
appears.

**Acceptance Scenarios**:

1. **Given** `ac02_vel0_off`, **Then** the product imports one note (60, 0, 480, 100), no warning.
2. **Given** `t4` and `t5` (plain and running-status encodings of overlapping key 64), **Then** both imports give
   (64, 0, 200, 100) and (64, 100, 200, 90), equal to the oracle.
3. **Given** `ac02_unmatched_off`, **Then** one note and warning `import.unmatched_note_off` at tick 480.
4. **Given** `ac02_missing_off`, **Then** one note (60, 0, 1920, 100) and warning `import.dangling_note_on` at tick 0,
   matching the oracle's `unclosed_note` flag.
5. **Given** `g14_plain` and `g14_running`, **Then** the product notes equal the oracle tuples for both encodings.

---

### User Story 3 - Channels, programs and controls survive export (Priority: P1)

A producer exports a song with drums, two melodic instruments, a sustain pedal and a pitch bend. Every event must be in
the file on the right channel, and no program change may appear that the song did not ask for.

**Why this priority**: R8F11-AC06; an unasked program change overrides the producer's instrument in the DAW.

**Independent Test**: Export the channel/control fixture; the oracle's event list (channel, program, controller,
bend) equals the hand-written list; re-import gives the same composition events.

**Acceptance Scenarios**:

1. **Given** a drum track with stored program 0, **When** exported, **Then** its events are on channel 10 (index 9)
   and the track has no program change.
2. **Given** melodic tracks with stored programs 33 and 0, **When** exported, **Then** each has exactly one program
   change at tick 0 carrying its stored program, on its own channel, and no other program change.
3. **Given** a sustain pedal (controller 64 on at 0, off at 1920) and pitch bends of +8191 and -8192 and 0, **When**
   exported and read by the oracle, **Then** each event appears at its tick with its value on its track's channel.
4. **Given** a stored program-change control at bar 2 on one track, **When** exported, **Then** that program change
   appears at its tick and on no other track.
5. **Given** the exported file, **When** the product imports it again, **Then** the notes, programs and controls
   equal the exported composition's (canonical compare), and no track's events move to another track.

---

### User Story 4 - Product refusals name the byte offset (Priority: P2)

When the product refuses a malformed file, the message names the byte offset, as the oracle does, while the error
code stays the same.

**Why this priority**: R8F11-AC05 product side (the plan lists "error text" for this feature); users can locate the
fault; codes stay stable for callers.

**Independent Test**: Read MG-1037's malformed fixtures with the product reader; each refusal keeps its code and its
message ends with ` at offset N`, where N equals the oracle's offset.

**Acceptance Scenarios**:

1. **Given** `ac05_vlq_too_long`, **Then** code `midi.bad_vlq` and message `... at offset 26`.
2. **Given** `ac01_oversize_chunk`, **Then** code `midi.truncated` and message `... at offset 14`, refused before any
   buffer of the declared size is made.
3. **Given** every malformed MG-1037 fixture and every planted corrupt file the product also refuses, **Then** the
   product offset equals the oracle offset or the difference is listed with its reason in the test's
   expectation table.

### Edge Cases

- A same-pitch overlap across two tracks is not an overlap (each track pairs on its own).
- Same pitch on different channels of one imported track is two keys (pairing is per channel and key).
- A note exactly abutting the next same-pitch note (end = next start) is not an overlap; no rewrite.
- An overlap of three notes chains: each earlier note is shortened before the next start; the report has two lines.
- Zero-length imported notes keep the existing `import.zero_length` warning and one-tick minimum.
- A file with no program change imports with the default program and gains none on re-export for drums; melodic tracks
  gain the tick-0 program of the stored program per the rule (documented, not accidental).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The export pairing rule MUST be stated in one place: current export version 3 shortens the earlier of
  two same-key notes to end one tick before the later start (minimum one tick); a unison double that cannot fit
  restarts one tick after the shortened note and keeps its own end; note count is preserved; every rewrite is reported
  with one line naming the track (number and name), the pitch, the earlier note's start, old end and new end, and the
  later note's start (and its new start when moved). Notes are ordered by start, pitch and stored id before the rule.
- **FR-002**: An overlap check MUST export the overlap cases and compare the oracle note list with the hand-written
  "after" list and the product report with the hand-written report lines, exactly.
- **FR-003**: An import compare MUST read MG-1037's fixtures with the product reader and import and compare the notes
  with the oracle tuples (pitch, onset, duration, velocity at 480 PPQ; track by name) and the warnings with the
  oracle's flags: `unmatched_off` ↔ `import.unmatched_note_off`, `unclosed_note` ↔ `import.dangling_note_on`.
- **FR-004**: The program-change rule MUST be: each melodic track gets exactly one program change at tick 0 with its
  stored program; a percussion track (channel index 9) gets one only when its stored program is not 0; any other
  program change comes only from a stored program-change control at its own tick and track.
- **FR-005**: A channel/control check MUST export a fixture with drums, two melodic tracks, sustain and bends and
  compare the oracle's per-track event lists with a hand-written list (channel, tick, kind, value).
- **FR-006**: A round trip (export, product import) MUST give the same notes, programs and controls per track.
- **FR-007**: Product reader refusals MUST append ` at offset N` (0-based file offset, the oracle's rule) to the
  message; error codes MUST NOT change.
- **FR-008**: Expected values MUST be hand-written (from the rule text) before the code runs; a planted wrong value per
  check (Clarifications list) MUST be rejected.
- **FR-011**: Product and oracle notes MUST be compared as multisets keyed by track name (Clarifications); allowed
  validity differences MUST be listed with a reason in the expectation table.
- **FR-009**: No exported byte of any existing fixture or golden may change (no new export version).
- **FR-010**: The checks MUST run as CTest `export.smf_contract` and use the MG-1037 oracle as a separate program
  (the product test never includes oracle code, the oracle never includes product code).

### Key Entities

- **Overlap case**: stored notes (before), expected file notes (after), expected report lines.
- **Program-change rule**: the per-track rule of FR-004.
- **Import compare row**: fixture, product notes and warnings, oracle tuples and flags.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of overlap cases keep their note count and match the hand-written after lists and report lines.
- **SC-002**: 100% of the MG-1037 fixtures used in the import compare give product notes equal to the oracle tuples,
  with every expected warning present.
- **SC-003**: The channel/control fixture shows 0 unexpected program changes and 0 events on a wrong channel.
- **SC-004**: Every product refusal of a malformed fixture names an offset equal to the oracle's (or a listed,
  explained difference).
- **SC-005**: Every planted wrong value is rejected; no existing golden or fixture byte changes.

## Assumptions

- The rule of FR-001 is the existing V3 behavior (MG-611/C08 record); this feature documents and tests it, it does
  not change it. The program-change rule of FR-004 is also current behavior; an export option without program changes
  is left to F22/F23 if producers ask for it (reversible default, open question 3 of the F11 planning note).
- Clip helpers named in the plan entry for smf.cpp are not needed by the product SMF layer; section clips are built in
  the export pack (MG-1040).
- MG-1025 moves the file I/O of `src/midi/smf.cpp`; this feature's implement waits for it (S12 order).
- The import compare converts product ticks to 480 PPQ with the same exact rule as the oracle; fixtures used are at
  480, 960 or 384 PPQ with whole results, except G10b/G10c which are excluded (they carry `ppq_not_integral`).
