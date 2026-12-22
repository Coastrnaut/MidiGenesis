# Feature Specification: A changed album bible field changes the controls of exactly the tracks it targets (MG-2985)

**Feature Branch**: `feat/r7-g145-album` (group R7-G145; no branch of its own)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Changed bible field changes the targeted track controls; a planted run where it does not must be rejected."

The words used here: the **album bible** is the album's shared plan (keys, tempo band, palette, signature, motifs); the
**planned tracks** are the track list that `studio album create --title T --keys K --tracks N` writes from the bible
(MG-1724); a track's **controls** are its planned values in the command output: id, title, key, tempo, slot and energy.
A bible field **targets** a track when the track's control is taken from it: key number k of n targets the tracks at
positions k, k+n, k+2n, ... (keys cycle in order).

## Clarifications

### Session 2026-12-22

- Q: Which bible field does the test change? → A: The keys, because `--keys` is the bible field `album create --tracks` reads per track; the tempo band is read too but cannot be set beside `--tracks`, so it is checked as fixed (tempo 120 everywhere).
- Q: How are the two plans made? → A: Two fresh projects (an album can be created only once per project), each importing the same main-01 song first; the second differs only in the second key.
- Q: What counts as "the same" for a non-targeted track? → A: All six controls equal as text (id, title, key, tempo, slot, energy); for a targeted track the five non-key controls equal and the key equals the new bible key.
- Q: How are the planted lists made? → A: From the second list as read, changed in the test: t3's key set to D major; t5's key set back to G major; both go through the same comparison, which must report a difference.
- Q: How are keys written in the output? → A: As the album stores them: "C major", "D major" (the `_` form on the command line is turned into a space).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Changing one key moves only its tracks (Priority: P1)

A person plans a five-track album with keys C major, G major and A minor, then plans it again with the second key
changed to D major. Only the tracks planned from the second key (t2 and t5) change key; every other control of every
track is the same.

**Why this priority**: a bible edit that moved other tracks, or did not move its own, would silently replan songs.

**Independent Test**: CTest `cli.album_bible_track_controls`.

**Acceptance Scenarios**:

1. **Given** keys "C major,G major,A minor" and 5 tracks, **When** the album is created, **Then** the track list gives keys
   C major, G major, A minor, C major, G major, tempo 120 (the middle of the default 60-180 band) for all, slots opener, up,
   down, up, closer.
2. **Given** keys "C major,D major,A minor" and 5 tracks in a second project, **When** the album is created, **Then** t2 and t5
   have key D major and every other control of all five tracks equals the first list.

---

### User Story 2 - A list that does not follow the change is rejected (Priority: P1)

**Independent Test**: planted lists in the same test.

**Acceptance Scenarios**:

1. **Given** the second list with t3's key also changed, **When** compared, **Then** it is rejected (a non-targeted track moved).
2. **Given** the second list with t5's key put back to G major, **When** compared, **Then** it is rejected (a targeted track
   did not move).

### Edge Cases

- One key only: every track is targeted by it.
- More keys than tracks: the extra keys target no track; changing one changes no control.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The track list MUST give, for each planned track, id, title, key, tempo, slot and energy.
- **FR-002**: Track i (1-based) MUST have key number ((i-1) mod n) + 1 of the n bible keys; every track's tempo MUST be the
  middle of the tempo band.
- **FR-003**: Changing bible key k MUST change the key of exactly the tracks it targets, and no other control of any track.
- **FR-004**: The comparison MUST reject the planted lists of User Story 2.
- **FR-005**: A third run with 2 tracks and the original three keys MUST give t1 and t2 the first two keys, so the third key
  targets no track (edge case).
- **FR-006**: No product change; offline, 0 USD; album checks advise and never reorder or change songs.

### Key Entities

- **Track controls**: id, title, key, tempo, slot, energy per planned track.
- **Targeted set**: the track ids planned from the changed bible field.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 5 controls lists rows change (t2, t5), each in key only; 3 of 5 rows are byte-identical.
- **SC-002**: 2 of 2 planted lists rejected.

## Assumptions

- `--keys` sets only the keys; the tempo band stays the default 60-180, so the tempo field is fixed in this test (the band
  is not settable together with `--tracks`).
- The track list is built from the committed album revision (the command reports what it stored).
- Test: `cli.album_bible_track_controls`.
