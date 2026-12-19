# Feature Specification: Arrange idea clips into a song form

**Feature Branch**: `feat/w1-g006-workspace`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1609 (ledger AC-2): "Collected idea clips can be arranged into a full song with named sections and a form, not
only joined end to end. Test backlog.cap_0223.ac02_clips_arranged_into_form [fail: Clips are concatenated without sections
or form.]"

An "idea clip" is a range of bars in a version the person kept in the song workspace (a named version, a branch head or
any other retained version). Clips are collected while sketching; this feature turns them into one song.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: Where do idea clips come from? → A: Any retained version of the same song workspace (named version, branch head or version id) with a bar range.
- Q: Does the arrangement replace the whole song or only add after it? → A: It replaces notes, chords and sections of the chosen branch's song; tempo, key, metre and track settings stay.
- Q: How is the form shown? → A: One letter per distinct clip in order of first use (A, B, C...), reported with the result and written into the version's reason.
- Q: How are default section names formed? → A: Section type with an initial capital and a per-type count ("Verse 1", "Verse 2"); a slot may give its own name.
- Q: Which limits apply? → A: 1..64 slots, each clip 1..64 bars, total at most 1,024 bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Build a song from my sketches (Priority: P1)

A musician has three sketches: a 4-bar verse idea, a 4-bar chorus idea and a 2-bar bridge idea, each in its own version.
They lay them out as Verse, Chorus, Verse, Chorus, Bridge, Chorus. The studio stores one new version whose song has six
named sections ("Verse 1", "Chorus 1", "Verse 2", "Chorus 2", "Bridge 1", "Chorus 3") at the right bars, each holding the
notes and chords of its clip, and reports the form "ABABCB".

**Why this priority**: joining clips end to end gives a list, not a song; the person needs sections and a form to work on.

**Independent Test**: arrange three planted clips with a repeated form and read the stored version's sections, bars, notes
and form.

**Acceptance Scenarios**:

1. **Given** clips and a form that uses a clip more than once, **When** the person arranges them, **Then** each form slot
   becomes one named section of the clip's length at the next bar, and its notes and chords are the clip's, moved to that
   section.
2. **Given** the arrangement, **When** it is stored, **Then** it is one new version of the chosen branch, prepared against
   the head the person saw, and the reported form gives one letter per distinct clip in order of first use.
3. **Given** two slots of the same clip, **When** the person reads the result, **Then** both sections hold equal notes
   (relative to their start) and carry the same section type, with different numbered labels.

### User Story 2 - Clear refusals (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a clip whose bars use another metre than the song, **When** arranging, **Then** it is refused naming the clip,
   and nothing is stored.
2. **Given** an empty form, an unknown clip, a clip range outside its version, or a form longer than 64 sections or 1,024
   bars, **When** arranging, **Then** it is refused with a reason and nothing is stored.
3. **Given** the branch head moved after the person prepared the arrangement, **When** it is stored, **Then** it is refused
   as stale and nothing is stored.

### Edge Cases

- A note that starts inside a clip but lasts past its end is shortened to the clip end (reported as a count).
- Notes that start before the clip are not taken.
- A clip track missing from the song is added with that clip's track settings; song tracks that no clip uses stay, empty.
- A locked track or section of the song refuses the arrangement through the workspace lock rules.
- Custom section names are allowed; without one, the name comes from the section type ("verse" becomes "Verse 1").

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The person MUST be able to define idea clips as (version, first bar, number of bars) and a form as an ordered
  list of slots, each naming a clip and a section type, optionally a section name.
- **FR-002**: Arranging MUST place slot i at the bar after slot i-1 ends, as a named section of the clip's length.
- **FR-003**: Each section MUST hold the clip's notes and chords that start in the clip range, moved by the same number of
  ticks, with notes and chords cut at the clip end.
- **FR-004**: Sections MUST get numbered labels per type ("Verse 1", "Verse 2") unless the slot names one; the result MUST
  report the form as letters A, B, C... by first use of each clip.
- **FR-005**: The result MUST be stored as one version of the chosen branch, by the person, prepared against the head the
  person saw, with a reason naming the form letters;
  stale, locked and read-only cases follow the workspace rules and store nothing.
- **FR-006**: Clips whose metre differs from the song's, unknown clips, ranges outside the version, an empty form, more than
  64 slots or more than 1,024 bars MUST be refused with the codes `arrange.clip_meter`, `arrange.clip_unknown`,
  `arrange.clip_range`, `arrange.form_empty` and `arrange.form_limit`, storing nothing.
- **FR-007**: The song's tempo and key (with their changes), track settings and metre MUST come from the branch head; only notes, chords and sections
  are replaced by the arrangement.

### Key Entities

- **Idea clip**: an id, a version and a bar range.
- **Form slot**: a clip id, a section type and an optional name.
- **Arranged song**: sections, notes and chords, plus the form letters and a count of shortened notes.

## Success Criteria *(mandatory)*

- **SC-001**: In the acceptance test the arranged song has exactly one section per slot with the expected labels and bars,
  and every section's notes equal its clip's notes moved to the section.
- **SC-002**: The reported form for a repeated layout is not the plain sequence of distinct clips (e.g. "ABABCB").
- **SC-003**: Every refusal stores nothing.

## Assumptions

- Clips come from versions of the same song workspace, so tracks are matched by their stable track ids.
- The song keeps one metre (the head's); mixed-metre arrangement is out of scope.
- Pickups (notes starting before a clip) are out of scope.
