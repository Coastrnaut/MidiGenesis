# Feature Specification: Region generation reads a chosen section as context

**Feature Branch**: `feat/g-musician-tools`
**Created**: 2026-12-21
**Status**: Draft
**Input**: MG-2208 (CAP-0567, AC-1): "The musician can choose a section of the song as context, and region generation reads
that whole section instead of only one bar before and after the scope."

## Clarifications

### Session 2026-12-21 (documented defaults, no question to the owner)

- Q: What already exists? → A: The context arm of region regeneration (MG-1061) reads one bar before and one bar after the
  regenerated bars; the motif option (MG-1062) echoes the notes of that one bar. No request can name a section.
- Q: How is the section chosen? → A: By its position in the song's section list (the first section is 1), in the same
  request that turns on the context arm.
- Q: Which side does the section replace? → A: A section that ends at or before the regenerated bars replaces the bar
  before; one that starts at or after their end replaces the bar after. The other side stays one bar.
- Q: What if the section overlaps the regenerated bars? → A: Refused, naming the section and the bars; nothing changes.
- Q: Without a chosen section? → A: Exactly as before (one bar each side), byte for byte.
- Q: Can a request name more than one section? → A: No, one section per request; the chord sounding at the scope start or
  end is still read at that edge.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Use a whole earlier section as context (Priority: P1)

The musician regenerates bars of the second verse and picks the first verse as context. The regeneration reads all of the
first verse: its last own note, its chords and other parts, and with the motif option its whole line, not only the bar
just before the regenerated bars.

**Independent Test**: a song whose bar just before the regenerated bars is empty, with a line in an earlier section.

**Acceptance Scenarios**:

1. **Given** an empty bar before the regenerated bars and a chosen earlier section with notes, **When** the region is
   regenerated with that section as context, **Then** the context before covers the whole section and is available, and
   the result differs from the one-bar result.
2. **Given** the motif option and a chosen section, **When** the region is regenerated, **Then** the echoed material is the
   section's line (all its notes of the track), and notes are placed from it.
3. **Given** a chosen section after the regenerated bars, **When** the region is regenerated, **Then** the context after
   covers that whole section.

### User Story 2 - Clear refusals and nothing changed without a choice (Priority: P1)

**Acceptance Scenarios**:

1. **Given** no chosen section, **When** the region is regenerated, **Then** the song is identical to the song before this
   feature.
2. **Given** a section number outside the list, or a section that overlaps the regenerated bars, **When** the region is
   regenerated, **Then** it is refused with a message naming the section, and the song is unchanged.
3. **Given** a chosen section without the context arm, **When** the region is regenerated, **Then** it is refused as a
   context-only option.

### Edge Cases

- A chosen section with no notes and no chords: that side is unavailable with reason "empty_window", as before.
- A section of zero bars: refused as outside the list.
- A section that runs past the end of the song: its window ends at the song end.
- The chosen section is the one directly before the regenerated bars: its whole length is read, not only its last bar.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A region regeneration request MUST accept one chosen context section, by its 1-based position in the song's
  section list, with the context arm only.
- **FR-002**: A section that ends at or before the start of the regenerated bars MUST be the context before; one that
  starts at or after their end MUST be the context after; the other side MUST stay one bar.
- **FR-003**: The context read from the chosen side MUST cover the whole section: its notes and chords, the track's last
  (before) or first (after) own note in it, and for the motif option its whole line of the track.
- **FR-004**: A section outside the list, of zero bars, or overlapping the regenerated bars MUST be refused with
  `regen.context_section`, naming the section; nothing changes.
- **FR-005**: Without a chosen section the result MUST be byte-identical to the result before this feature.
- **FR-006**: The report MUST name the chosen section and the window read.

### Key Entities

- **Context section**: position in the song's section list, side (before or after), window [start, end) in ticks.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: With an empty bar before the regenerated bars, choosing an earlier section makes the context before
  available, with a window equal to that section, and the echoed line holds all of the section's notes of the track.
- **SC-002**: Without a chosen section, every existing region-context, motif-continuity and fair-comparison test keeps its
  result.
- **SC-003**: The planted fault "generation reads only one bar whatever section is chosen" fails the test.

## Assumptions

- Core generation only; the studio, command-line and agent routes to choose the section are a proposed follow-up (the
  context arm itself has no studio control yet).
- Offline and deterministic; no new dependency.
