# Feature Specification: analyze says why there is no chord-tone share

**Feature Branch**: `feat/mg-4739-analyze-chord-reason`

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4739 (research sweep C): "analyze prints chord_tone_time null with the reason when there are no chords, as the adherence report does"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A song without chords gets no false zero (Priority: P1)

A person runs `midigenesis analyze` on a song that has no chords, for example an imported MIDI file. Today every melodic track shows a
chord-tone share of 0, which reads as "no note fits the harmony". There is no harmony to compare with. The report should say so.

**Why this priority**: the number is false, and people and programs judge songs by it.

**Independent Test**: analyze one song without chords and one with chords, before and after the change.

**Acceptance Scenarios**:

1. **Given** a song without chords and with a melody, **When** it is analysed, **Then** each track's chord-tone share and strong-beat share are
   empty (null), and the track's reason is "no chord map".
2. **Given** a song with chords, **When** it is analysed, **Then** the output is byte for byte the same as before.

### Edge Cases

- A song without chords and without melodic notes: the list of tracks is empty, as today.
- A song with chords whose melody never sounds over one: the share is a true 0 and stays 0, without a reason.
- A song with chords and no strong-beat note: the strong-beat share is null as today, without a reason, because its output must not change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For a song without chords, `analyze` MUST give null for `chord_tone_time` and `strong_beat_chord_tones` of every track in
  `melodyChordFit`.
- **FR-002**: Each of these tracks MUST then carry `reason` with the words of the adherence report, "no chord map".
- **FR-003**: The other values of the track (notes, role, share in the scale, range) MUST stay as they are.
- **FR-004**: For a song with chords the whole output MUST stay byte-identical; no `reason` is added.
- **FR-005**: The command reference MUST say when the two shares are null.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a song without chords, 0 tracks show a number for the two shares and all of them show the reason.
- **SC-002**: On a song with chords, 0 bytes differ from the output of the version before this feature. That output is stored: `analyze --all` of the song
  tempo_key_changes.mgproj, in tests/fixtures/r6_registry_report/legacy_analyze_all_tempo_key_changes.json as of commit cc3d982323
  (2026-12-21). Line ends are made equal before the two are compared.

## Assumptions

- The strong-beat share is false for the same reason, and the adherence report empties it too, so it is included.
- The song-level metrics already say "no chord map" and don't change. The adherence report doesn't change.
