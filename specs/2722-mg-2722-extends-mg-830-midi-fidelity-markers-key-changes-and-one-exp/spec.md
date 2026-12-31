# Feature Specification: MG-2722 import trusts no default key and reports duplicated notes; MG-830 residuals proved

**Feature Branch**: `feat/r7-g091-export`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2722 (extends passed MG-830, part 1 of 2; source R8-449). AC-1: lock guard by event
identity; unresolved note matches in the merge report; DAW display comparison (mode fallback of the SMF key signature in
song.mid); provenance mark on song.mid and song.musicxml; untrusted key meta (often a default C major) and a report of
zero-length, duplicated and unmatched notes on import; plan fields kept. AC-2: a single report comparison does not
establish every MIDI export surface and overlap diagnostics. Tests backlog.r8_449.ac01..ac06."

## Clarifications

### Session 2026-12-22

- Q: Which key signature counts as "at tick 0"? → A: the key the import settles on for tick 0 (after MG-830's conflict rule); the check runs only when it is C major and declared.
- Q: Which notes count toward the 70% share? → A: every imported note onset on every track except channel 10 (drums have no key).
- Q: Does a duplicated note warning change the counts of unmatched or dangling notes? → A: no; it is an extra warning only.
- Q: Which ids does the split propose? → A: new ids for the lead to allocate: lock guard by event identity on reimport; unresolved matches in the merge report; AI mark on production song.mid; every-surface export report comparison.

### Session 2026-12-23

- Q: Which planted files prove SC-001, and is there a duplicate-note file with no duplicate? → A: (reader acac, import.md CHK010) the two positive and five negative key fixtures are named in SC-001, and a file that strikes one pitch on two channels and again after its note-off gives no import.duplicate_note.

## Scope and split

The ledger item bundles six asks and is estimated well over 3 hours, so this feature builds the standalone part and
proposes a split (brief rule: build the standalone part and propose a split). MG-2723 owns plan fields and the marks;
this feature only proves them with its own tests.

- **Built here**: on MIDI import, duplicated notes are reported (import.duplicate_note), and a C major key signature at
  tick 0 that does not fit the notes is reported as untrusted (import.key_untrusted).
- **Proved here with named tests over what exists**: zero-length and unmatched notes are reported on import (MG-830,
  MG-879); the song.mid export report names the mode fallback of the key signature (MG-648, MG-830); the provenance mark
  is on the exported MIDI and score (MG-1225, read back with MG-2723's reader); plan fields are kept (MG-2723).
- **Proposed split (not built)**: a lock guard by event identity on DAW reimport (MG-1392 refuses any locked song today);
  unresolved note matches shown in the merge report; an AI-mark option on the production song.mid route; the comparison
  of export reports across every MIDI export surface (AC-2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Import says when a file's key or notes cannot be trusted (Priority: P1)

A musician imports a MIDI file a DAW wrote. Many DAWs write a C major key signature by default even for a song in
another key, and some leave doubled notes. The import keeps the song exactly as read but says so: a key signature that
does not fit the notes is flagged, and every duplicated note is listed, beside the existing zero-length and unmatched
note warnings.

**Why this priority**: AC-5; a wrong key silently steers analysis, generators and critique.

**Independent Test**: Import planted files: an A minor-ish tune in E major notes with a C major signature; a C major tune
with a C major signature; a file with a doubled note; a file with a zero-length note and an unmatched note-off.

**Acceptance Scenarios**:

1. **Given** a file with a C major key signature at tick 0 and 16 or more notes of which fewer than 70% of onsets are in
   the C major scale, **When** imported, **Then** the report has import.key_untrusted with the share, and the song key is
   still C major as read.
2. **Given** a C major tune with a C major key signature, **When** imported, **Then** there is no import.key_untrusted
   (planted contrast).
3. **Given** a file whose C major signature comes with an mg:key text (MidiGenesis's own export), or with fewer than 16
   notes, **When** imported, **Then** there is no import.key_untrusted.
4. **Given** a file where a pitch is struck again on the same track and channel while it still sounds, or two notes are
   identical, **When** imported, **Then** the report has one import.duplicate_note per duplicated note with track and
   tick; the notes imported are the same as before this feature.
5. **Given** a file with a zero-length note and a note-off without note-on, **When** imported, **Then** import.zero_length
   and import.unmatched_note_off are reported (existing behaviour, proved).

### User Story 2 - The existing MG-830 guarantees are proved by this id's tests (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a song in D dorian exported as song.mid by the production route, **When** its export report is read,
   **Then** it names the key approximation (dorian written as its parent signature) (AC-3).
2. **Given** a marked bundle export, **When** full_composition.mid and score.musicxml are read back, **Then** both carry
   the AI provenance mark (AC-4, bundle route; the production route is in the split).
3. **Given** a song exported with plan marks, **When** imported, **Then** section energy and tension and motifs come back
   (AC-6, through MG-2723).

### Edge Cases

- A note struck again on another channel or another track is not a duplicate.
- A pitch struck again after its note-off is not a duplicate.
- Drums (channel 10) count for duplicates like any other channel but are left out of the key share.
- A key signature other than C major is not checked (the default a DAW writes is C major).
- A key change later in the song is not checked; only the signature at tick 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Import MUST report import.duplicate_note for each note-on of a pitch that is still sounding on the same file
  track and channel (including an identical second note), with its track and tick. The notes imported MUST stay as before.
- **FR-002**: Import MUST report import.key_untrusted once when the file's key at tick 0 comes from a C major key
  signature, the file has no mg:key text, it has at least 16 note onsets off channel 10, and fewer than 70% of them are in
  the C major scale; the message gives the share in percent. The song key MUST stay as read.
- **FR-003**: No other import result changes; no export bytes change.
- **FR-004**: Tests backlog.r8_449.ac03 (mode fallback in the song.mid report), ac04 (mark on bundle MIDI and score),
  ac05 (key trust and bad-note report) and ac06 (plan fields kept) MUST prove US1 and US2, each with a planted contrast.
  backlog.r8_449.ac01 and ac02 (lock identity, merge report) are not built here; they go to the split.
- **FR-005**: No provider, no network, planted fixtures only; the core stays Qt-free.

### Key Entities

- **Import warning**: code, message, track, tick (existing structure, two new codes).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted files, import.key_untrusted appears exactly when the rule of FR-002 holds and
  import.duplicate_note counts equal the planted duplicates. The two positive key fixtures are an E major tune of 21
  notes under a C major signature (share 42%) and the same tune cut to 16 notes, the minimum (share 43%); the five negative
  ones are a C major tune, the E major tune with an mg:key text, the E major tune of 15 notes, the E major tune without a
  signature, and 16 C major notes beside 21 off-key drum hits. A file that strikes one pitch on two channels and again
  after its note-off gives no import.duplicate_note.
- **SC-002**: No export golden changes. The four import expectations of export.smf_contract whose fixture strikes pitch 64
  again while it sounds (t4, t5, g14_plain, g14_running) gain one line "warning import.duplicate_note tick 100"; their notes
  are unchanged, and the independent oracle is compared without that product-only warning.
- **SC-003**: The split items are named in the report with a proposed new id each.

## Assumptions

- The 70% share and 16-note minimum are reversible defaults (lead decision under the autonomous rule).
- "Duplicated" means overlapping same pitch on one channel of one file track; two notes of one pitch on different
  channels are deliberate doubling.

## Notes: proposed split (part 2 of 2, new ids for the lead to allocate)

The ids, allocated on 2026-12-31 (lead ruling 582):

- Lock guard by event identity (old AC1, test ac01): **MG-5380**.
- Unresolved note matches in the reimport report (old AC2, test ac02): **MG-5381**.
- Every MIDI export route compared (old AC-2): **MG-5382**.
- AI mark on the production export: **new id, still to be allocated** (row "production-export-ai-mark" in closeout/ledger-leftovers-1231.md). The
  command refuses `--ai-provenance` with `--format production` (src/cli/studio/studio_album_export.cpp:294-295), and File > "Export production
  MIDI..." has no such choice. `--format mid`, `musicxml` and `package` write the mark already (MG-1225).

The proposal as it was written:

- **Lock guard by event identity on DAW reimport** (ledger AC1, test ac01): today MG-1392 refuses any locked song
  (ws.reimport.locked); part 2 would let a reimport through when every locked note comes back as the same event (track,
  onset, pitch, length) and list each changed locked note in a lock check report.
- **Unresolved note matches in the merge report** (ledger AC2, test ac02): show the mg.match/1 groups (MG-3676) that stay
  unresolved after a reimport in the merge report.
- **AI mark option on the production song.mid route** (part of ledger AC4): the bundle route carries the mark (proved by
  ac04); the production route has no mark option yet.
- **Every MIDI export surface compared** (ledger AC-2): one test that runs the RP-178 overlap fixture through every MIDI
  export path and compares their reports line for line.
