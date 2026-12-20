# Feature Specification: Accompaniment that follows a played part

**Feature Branch**: `feat/g-engines` (spec folder `specs/1535-mg-1535-generation-engines-musician-create-part-1-of-2`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-1535 (generation engines, musician: create, part 1 of 2; source CAP-0180; nearest MG-634, MG-033,
MG-283). AC-1: accompaniment generated against a played part follows the played tempo and the harmony of the played
notes. Test `backlog.cap_0180.ac01_accompaniment_follows_played_tempo` [fail: the accompaniment plays at a fixed
120 BPM whatever the input tempo].

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Does the accompaniment get its own key, or the played song's? → A: The played song's key (and key changes); the harmonizer reads the key at the first played bar.
- Q: Should existing tracks other than the played part be kept? → A: No. The accompaniment song holds the played part, the chord track and the bass track only; other tracks of the played song are left out (the caller can merge).
- Q: Which harmonic grammar and split rule apply by default? → A: The MG-1469 defaults (grammar pop, two chords per bar allowed), selectable by option.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Accompaniment at the tempo I played (Priority: P1)

A musician plays a part (for example a melody recorded from a keyboard and imported as a MIDI file at 92 BPM, slowing
to 76 BPM later) and asks for an accompaniment. The accompaniment must sit in the same time as the played part: the
same tempo, the same tempo changes, the same meter, its chords starting on the played bars.

**Why this priority**: the acceptance criterion's failure mode is an accompaniment at a fixed 120 BPM.

**Independent Test**: build an accompaniment for a played part at 92 BPM with a change to 76 BPM at bar 3, and compare
its tempo map, meter and bar start times (in seconds) with the played part's.

**Acceptance Scenarios**:

1. **Given** a played part at 92 BPM, **When** the accompaniment is generated, **Then** the accompaniment song's tempo
   at every bar is 92 BPM, never 120.
2. **Given** a played part whose tempo changes at bar 3 and whose meter is 3/4, **When** the accompaniment is
   generated, **Then** it carries the same tempo changes at the same positions and the same meter, and each bar starts at
   the same time in seconds as in the played part.
3. **Given** the same played part and options, **When** the accompaniment is generated twice, **Then** the results are
   identical.

---

### User Story 2 - Accompaniment in the harmony I played (Priority: P1)

The chords of the accompaniment come from the played notes: the notes on strong beats are tones of the chord sounding
under them, and the bass plays the chord roots.

**Why this priority**: second half of the acceptance criterion.

**Independent Test**: a played arpeggio that outlines D minor, B-flat, F and C, one chord per bar, gives accompaniment
chords whose tones hold every strong-beat played note, and a bass whose notes are the chord roots.

**Acceptance Scenarios**:

1. **Given** a played part outlining one chord per bar, **When** the accompaniment is generated, **Then** at least 80%
   of the played strong-beat notes are chord tones of the chord sounding under them (100% for the planted arpeggio).
2. **Given** the accompaniment, **When** its tracks are read, **Then** it has the played part unchanged, a chord track
   and a bass track; every chord-track note at a chord's start is a tone of that chord; every bass note's pitch class is
   the root of the chord sounding at its start.
3. **Given** a played part transposed up a whole tone, **When** the accompaniment is generated, **Then** the chords
   differ (they follow the played notes, not a fixed progression).

### Edge Cases

- A played part with no notes: refused with `accompany.empty_part`, nothing generated.
- A track that does not exist in the played song: refused with `accompany.unknown_track`.
- Drums or percussion as the played part: refused with `accompany.unpitched_part` (no harmony to follow).
- A played part that starts mid-song (first note in bar 5): chords and accompaniment cover only the bars from the first
  to the last played note.
- A played song that declares no tempo (`tempoDeclared` false): the accompaniment keeps that, so the exported file
  writes no tempo either and readers apply the same default as for the played file.
- A key the harmony library does not know: refused with the harmonizer's code `harmonize.bad_key`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Given a played song and the track holding the played part, the system MUST produce an accompaniment song
  holding the played part unchanged, a chord track and a bass track.
- **FR-002**: The accompaniment song MUST carry the played song's tempo map (every tempo change, at the same tick),
  meter changes, ticks per quarter, key and tempo-declared flag, so every bar starts at the same time in seconds.
- **FR-003**: The chords MUST be chosen from the played notes (MG-1469 harmonizer, the chosen grammar, default pop),
  over the bars from the played part's first to last note, and stored as the accompaniment song's chords.
- **FR-004**: The chord track MUST sound each chord as a block chord over its span inside the chord register (default
  48..67); the bass track MUST play each chord's root on the chord's start, held for its span, inside the bass register
  (default 36..52).
- **FR-005**: Refusals MUST be explicit: `accompany.unknown_track`, `accompany.empty_part`, `accompany.unpitched_part`,
  and the harmonizer's own codes.
- **FR-008**: The accompaniment song MUST use the played song's key and key changes, and hold only the played part, the
  chord track and the bass track (other tracks of the played song are left out).
- **FR-006**: The result MUST report the number of chord spans, the share of strong-beat played notes that are chord
  tones, and the tempo of the first bar.
- **FR-007**: Deterministic (no random draws); part of the Qt-free core.

### Key Entities

- **Played song**: a song (for example an imported MIDI file) with its tempo map, meter, key and the played track.
- **Accompaniment song**: the played part plus the chord and bass tracks, the chords, and the copied timing.
- **Accompaniment report**: chord spans, strong-beat chord-tone share, first-bar tempo.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For played parts at 92 BPM and at 92 then 76 BPM, 100% of bars start at the same time (to the
  microsecond) in the accompaniment as in the played part; 0 bars at 120 BPM.
- **SC-002**: For the planted arpeggio, 100% of strong-beat played notes are chord tones; every bass note is a chord root.
- **SC-003**: A planted accompaniment at a fixed 120 BPM fails the tempo check (the test can catch the failure mode).

## Assumptions

- "The played tempo" is the tempo map the played song carries (as imported from its MIDI file); estimating a tempo from
  unquantised timing is out of scope (a later part).
- The accompaniment is the core entry point; studio, CLI and MCP surfaces are a later part (part 2 of 2).

## Dependencies

- MG-1469 harmonizer (`harmonizeMelody`, `chordTrackNotes`).
- Core time map (tempo and meter changes, tick-to-seconds).
