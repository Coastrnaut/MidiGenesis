# Feature Specification: A fair-pair setting that really listens to the other tracks

**Feature Branch**: `feat/mg-3556-3560`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3560, follow-up of MG-1384: the labels 'fits the other tracks' and 'repeats the motif' must be true across the whole song. Acceptance: the setting reads the other tracks over the whole song, with one case per label that fails before and passes after."

## Background

The A/B page's fair pair (MG-1384) makes two offline versions of one track that differ in one setting. Its two settings were first called "fits the other tracks" and "repeats the song's motif", but neither looked at another track's notes or at the song's motif. Amendment 001 of MG-1384 renamed them to what they do ("joins the bars around it", "repeats the motif of the bar before"), refused them on the whole song, and reserved this feature for a setting that really listens to the other tracks.

## Clarifications

### Session 2026-12-18

- Q: Which distances are a clash? → A: 1 or 11 semitones modulo 12 (a minor second, a major seventh, a minor ninth and their octaves); unisons, octaves and every other distance are allowed.
- Q: Which tracks are listened to? → A: every track of the starting version except the track being made, drum and percussion tracks, and muted tracks (they are not heard).
- Q: Does the new setting also join the bars around the range? → A: No. It is independent of joining: side A of "fits the other tracks" is the plain version, so the pair differs in listening only.
- Q: Can commands or AI tools ask for the new settings? → A: Not in this feature; the fair pair is made from the A/B panel, as today.
- Q: Is the number of section starts left without the motif shown in the panel? → A: Not in this feature: the regeneration's report counts it (moved, left-out, placed and left-out starts); the panel keeps its MG-1384 texts. Measured by core.fair_listen.
- Q: Where does the motif's transposition search stop? → A: Shifts from 0 outward, -1 before +1, up to 11 semitones each way; the motif's notes must stay inside the track's range.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - "Fits the other tracks" is true (Priority: P1)

A person picks a track, the whole song or some bars, a seed, and the setting "Fits the other tracks". Side A is the plain version; side B is the same generation with the setting. Wherever another track plays at the same time, no new note of side B rubs a semitone against it (a clash: 1 or 11 semitones modulo 12).

**Why this priority**: it is the claim the label makes; the old setting did not keep it.

**Independent Test**: on a song with a sustained chord part, make the pair on the whole song with a seed for which the plain version clashes: side B has no clash, side A has at least one.

**Acceptance Scenarios**:

1. **Given** a song with another track playing, **When** the person makes a pair with "Fits the other tracks" on the whole song, **Then** the pair is made (the whole song is allowed) and no new note of side B sounds a semitone (or a seventh or ninth a semitone off an octave) against a note of another track sounding at the same time.
2. **Given** the same request with the old setting "Joins the bars around it" on bars that have bars around them, **When** the plain version clashes, **Then** the old setting's version can clash too (it does not listen); the new one does not.
3. **Given** a song in which no other pitched track plays in the chosen bars, **When** the person asks for the setting, **Then** it is refused with a reason before anything is stored.

---

### User Story 2 - "Repeats the song's motif" is true (Priority: P1)

The person picks "Fits the other tracks and repeats the song's motif". Side A is the version that fits the other tracks; side B also opens every section of the chosen bars with the song's motif for that track: the same rhythm and the same steps between notes, moved up or down as a whole only to fit the other tracks.

**Why this priority**: the second label's claim; the old setting only echoed the bar before the range, once.

**Independent Test**: on a song with sections, make the pair on the whole song: in side B every section start opens with the motif's rhythm and steps; in side A (and with the old setting) not every one does.

**Acceptance Scenarios**:

1. **Given** a song with four sections and a motif in the track's first bar, **When** the pair is made on the whole song, **Then** each of the four sections of side B starts with the motif's rhythm and steps, and side B still has no semitone clash with other tracks.
2. **Given** a section start where no transposition of the motif fits the other tracks and the track's register, **When** the pair is made, **Then** that section is left without the motif (side B's notes there stay those that fit the other tracks), and the regeneration's report counts it as left out.
3. **Given** a track with fewer than two notes in every bar, **When** the person asks for the setting, **Then** it is refused with a reason before anything is stored.

---

### User Story 3 - The pair stays fair and honest (Priority: P2)

The pair's records say which setting made each side, a pair judged fair differs in that one setting only, and the old settings, records and notes are unchanged.

**Acceptance Scenarios**:

1. **Given** a pair made with a new setting, **When** its records are read, **Then** A and B name their methods ("plain generation" and "fits the other tracks", or that and "fits the other tracks and repeats the song's motif") and the verdict is "Fair pair".
2. **Given** a plain side and a side made with "repeats the song's motif", or a side of an old setting and a side of a new one, **When** they are judged, **Then** the verdict is "Not a fair pair" with the reason.
3. **Given** the old settings and old records, **When** they are used or read, **Then** their notes, names and verdicts are as before.

### Edge Cases

- The track being made is a drum or percussion track: "fits the other tracks" has no pitch to fit and is refused for it.
- Other drum or percussion tracks and muted tracks are not listened to.
- A new note that clashes moves to the nearest pitch inside the track's range that does not clash (the lower one on a tie, at most 6 semitones away); when there is none it is left out and counted.
- Other tracks that are also being made in the same request are not listened to; the fair pair makes one track.
- A song without sections: the motif opens every four bars from the first chosen bar.
- The motif's span is cut at the next section start or the end of the chosen bars.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fair pair MUST offer two more settings, "fits the other tracks" and "fits the other tracks and repeats the song's motif", next to the two existing ones.
- **FR-002**: With "fits the other tracks", no new note of the made side MUST sound a clash (1 or 11 semitones modulo 12) against a note of a listened-to track sounding at the same time; it MUST read the other tracks over all the chosen bars, the whole song included.
- **FR-003**: A clashing new note MUST move to the nearest pitch within 6 semitones and the track's range that does not clash (lower on a tie), else be left out; the regeneration's report MUST count the moved and the left-out notes.
- **FR-004**: With "repeats the song's motif", every section start in the chosen bars MUST open with the song's motif for the track (its rhythm and pitch steps, transposed as a whole by the smallest shift that fits FR-002 and the track's range), and a start where none fits MUST be left without it and counted.
- **FR-005**: The song's motif for a track MUST be that track's notes in the first bar of the starting version that holds at least two of its note onsets.
- **FR-006**: A setting that has nothing to work with MUST be refused before anything is stored, with a reason and what to do: no other pitched track plays in the chosen bars; the track is a drum or percussion track; the track has no bar with two notes (motif).
- **FR-007**: The pair made with "fits the other tracks" MUST compare the plain version (A) with it (B); the pair with the motif MUST compare "fits the other tracks" (A) with it (B), as the existing settings do; the records MUST name each side's method and the verdict MUST accept only these pairs and the existing ones.
- **FR-008**: The existing settings, their records, names, refusals and notes MUST be unchanged.
- **FR-009**: The panel MUST offer the new settings and allow the whole song for them.

### Key Entities

- **Clash**: a new note and a note of another pitched track that sound at the same time a semitone apart modulo the octave (distance 1 or 11 semitones modulo 12).
- **Song's motif**: the track's notes in its first bar with at least two onsets; its rhythm (onset offsets, lengths) and steps (pitch differences from its first note).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: One case for "fits the other tracks": on a fixed song and seed, side A (plain) has at least one clash and side B has none, on the whole song.
- **SC-002**: One case for "repeats the song's motif": on a fixed song with four sections, side A opens fewer than four sections with the motif and side B opens all four, with no clash.
- **SC-003**: The existing fair-pair checks pass unchanged.

## Assumptions

- The setting is offline and native, like the existing ones; no AI provider is involved.
- The fair pair is a studio A/B tool: it never writes the branch, so no chart export, funk or industrial score or delivered song changes (lead guard rail); generation without the new settings is unchanged.
- Semitone clashes are the measurable meaning of "fits"; wider questions of style are not claimed.
