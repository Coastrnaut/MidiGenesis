# Feature Specification: Per-song listening notes (MG-3663)

**Feature Branch**: `feat/mg-3657-factory-post` (group branch; spec folder `specs/3663-mg-3663-factory-notes`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3663 AC-1..AC-3 (owner decision 200, parity row 141 and G-1): each delivered song gets notes.txt as
the harness wrote it: "not listened to" until a person records listening, where to listen, the read-back, likeness
remarks; generated from the record, never hand-edited; a person's listening note is a recorded event.

## Clarifications

### Session 2026-12-17

- Q: Which lane is the lead for the highest-note place? → A: the dialect's lead lane by role: CLAV-led funk uses the
  first of LEAD, HORN, CLAV that plays; industrial uses the first of LEAD, SYNL, GTL that plays; else the place is left
  out.
- Q: What does "tracks playing" in a section count? → A: lanes with at least one note starting inside the section.
- Q: Which date is used? → A: the UTC date (YYYY-MM-DD) of the attempt's post event; listen events use their own date.
- Q: Where do held-song notes go? → A: only to `--out FILE` or standard output; deliver never writes held notes (it
  refuses held songs).
- Q: How are banned words matched? → A: whole words, case-insensitive, in the generated text excluding quoted chart text
  (titles and section names are the song's own words and are not checked).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every delivered song carries its notes (Priority: P1)

A person opens a delivered song folder and reads notes.txt: what the song is, its facts, that nobody has listened to it,
where to listen, what the automatic check remarked, the groove read-back with "listen here" marks, the tracks by role,
the sections with their times and track counts, likeness remarks and what each file is.

**Why this priority**: The harness's notes were how a person chose what to play; parity requires them.

**Independent Test**: Deliver the dev chart; notes.txt is in the folder, its hash is in the delivery record, and it holds
"Nobody has listened to it yet", a "Listen for:" block and a "Sections:" block; generating again gives the same bytes.

**Acceptance Scenarios**:

1. **Given** a ready song, **When** delivered, **Then** notes.txt is written once with the rest and listed in the delivery
   record; a later version writes "notes - version N.txt".
2. **Given** the same record, **When** notes are generated twice, **Then** the bytes are equal (no clock, no randomness).
3. **Given** notes text, **When** checked against the banned quality words, **Then** none appear.

---

### User Story 2 - Listening is a recorded event (Priority: P1)

A person who listened records it as a `listen` event with their note. From then on the notes say who listened, when, and
the note, instead of "Nobody has listened to it yet". Nobody edits notes.txt by hand.

**Why this priority**: AC-2; a claim of listening must be traceable to a person.

**Independent Test**: Record a listen event by `person:dev`; the generated notes name the person and the note; a listen
event by a tool or agent author is refused.

**Acceptance Scenarios**:

1. **Given** a `listen` event by a person, **When** notes are generated, **Then** the line "Listened to by dev on DATE:
   NOTE" replaces the not-listened sentence.
2. **Given** a `listen` event by `tool:` or `agent:`, **When** appended, **Then** it is refused (`factory.usage`).

---

### User Story 3 - Notes for a held song (Priority: P2)

`factory notes` writes the notes of any song, held or ready, to a named file outside the song folder; a held song's notes
start with "HELD BACK:" and its reasons, and end with the chart lines that could not be read.

**Independent Test**: A held dev song's notes start with "HELD BACK:"; writing into the song folder is refused.

### Edge Cases

- A song with no attempt or no built chart: `factory.notes.unbuilt`.
- No chorus section: the chorus place is left out; no lead lane notes: the highest-note place is left out.
- The output file exists: refused, nothing replaced.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** notes text from the latest attempt's record, its chart (rebuilt in memory) and the song's events, in this
  order: title; "Number NNN. Built by the MidiGenesis song factory, attempt N (KIND), DATE." (DATE from the post event);
  facts line "B bars, M:SS long, BPM bpm, METRES[, TUNING], U of N tracks used."; the listening line; "Listen for:" places;
  "Remarks of the automatic check:" (judge remarks and holds not marked on purpose); "Groove read-back (triggers a listen,
  does not rank the song):" with "  <- listen here" on entries that did not pass; "Tracks:" grouped by role; "Sections:"
  with "NAME at M:SS, B bars (K tracks)"; "Likeness:" remarks and exemptions when present; fixed file explanations.
- **FR-002** Listening line: "Nobody has listened to it yet: everything below is read from the notes." unless the song has
  `listen` events; then one line per event "Listened to by NAME on DATE: NOTE".
- **FR-003** Places: the barest section (fewest tracks playing, not the first), the first section named with "chorus",
  the fullest section (most tracks playing), and the highest note of the lead lane, each "- LABEL at M:SS (bar B, SECTION)".
- **FR-004** The text never contains the banned quality words (good, great, catchy, beautiful, sounds, strong, best,
  quality, excellent); metrics appear as guards and read-back only.
- **FR-005** Deliver writes notes.txt (or "notes - version N.txt") with the other files and lists its hash.
- **FR-006** `factory notes SONGDIR [--out FILE]` prints the notes or writes them once to FILE outside the song folder;
  held songs get the "HELD BACK:" header and the unreadable lines.
- **FR-007** Event kind `listen` (author `person:` only, reason = the note) joins the event kinds.
- **FR-008** Offline; byte-stable for the same record and events.

### Key Entities

- **Notes text**: generated, never stored in the song folder.
- **Listen event**: `mg.factory.event/1` kind listen.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** Two generations from the same song give identical bytes.
- **SC-002** Zero banned words in generated notes of the dev fixtures.
- **SC-003** 100% of deliveries in tests include notes in the delivery record.

## Assumptions

- The model and harness-specific sentences (FluidSynth preview, Claude's plan) are not claimed; the factory states only
  what its record holds. The variant (twist) line needs the brief, which the record does not hold; it is left for the
  brief-driven create path.
