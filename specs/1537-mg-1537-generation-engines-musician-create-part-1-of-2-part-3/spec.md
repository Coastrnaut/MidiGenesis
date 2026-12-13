# Feature Specification: Melody generation keeps fixed anchor notes

**Feature Branch**: `platform/macos-arm64` (macOS music lane; spec folder `specs/1537-mg-1537-generation-engines-musician-create-part-1-of-2-part-3`)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1537 (generation engines, musician: create, part 3: melody engine, anchor notes; source CAP-0180; nearest
MG-634, MG-033, MG-283). AC-3: melody generation keeps every fixed anchor note at its time and pitch and joins anchors
with transitions the melody rules accept. Test `backlog.cap_0180.ac03_melody_keeps_anchor_notes` [fail: an anchor is
moved or dropped, or a transition breaks the range or leap rule]. Lane rules (lead, 2026-12-12 15:15 EST): code only
in src/generators, src/arrange, src/composer, src/theory and their tests; tests written and compiled, not run.

## Clarifications

### Session 2026-12-12

Autonomous run: each answer is the recommended reversible default (no blocking questions, owner rule 2026-12-04).

- Q: Which melody rules must the joining transitions follow? → A: The MG-222 constrained-search rules: every pitch inside the register [low, high], every interval between neighbouring notes at most the leap limit (7 semitones by default), strong beats on chord tones of the current chord and the other notes in the key's scale. Anchors themselves are exempt from the scale and chord-tone rules (they are the musician's notes) but not from the range and leap rules.
- Q: What happens when the strong-beat chord-tone rule makes anchors impossible to join? → A: The search is retried once with every scale pitch allowed on strong beats; if it still has no solution, it is refused with `melody.anchor_infeasible` and nothing is generated (FR-005).
- Q: May an anchor start between beats or be shorter than a beat? → A: Yes; the beat grid around it is cut so the anchor keeps its exact start and length, and the rest of the beat becomes a free note (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Keep my notes, fill the rest (Priority: P1)

A musician fixes a few notes (an opening note, a peak, a closing note) and asks for a melody. Every fixed note must
appear exactly where they put it, and the generated notes between them must follow the melody rules.

**Why this priority**: the whole acceptance criterion.

**Independent Test**: a four-bar D minor context with three anchors (one starting between beats).

**Acceptance Scenarios**:

1. **Given** three anchors, **When** the melody is generated, **Then** each anchor is a note of the result with its
   start, length and pitch unchanged.
2. **Given** the result, **When** neighbouring notes are compared, **Then** every interval is at most the leap limit and
   every pitch is inside the register.
3. **Given** the result, **When** it is checked for overlaps and gaps, **Then** the notes follow each other without
   overlap from the first bar to the end of the last bar.
4. **Given** the same anchors and seed, **When** generation runs twice, **Then** the results are identical.
5. **Given** an anchor outside the register, **Then** `melody.anchor_out_of_range` is returned.
6. **Given** two anchors that overlap, **Then** `melody.anchor_overlap` is returned.
7. **Given** two back-to-back anchors an octave apart (leap 12 > 7), **Then** `melody.anchor_infeasible` is returned.

### Edge Cases

- No anchors: the result is the plain grid melody (all cells free); not an error.
- An anchor starting outside the bars: `melody.anchor_out_of_range`.
- An anchor with a non-positive length or a velocity outside 1-127: `melody.anchor_invalid`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: An anchored melody entry point MUST take the strategy input (context, bars, register), a list of anchors
  (start, length, pitch, velocity), a leap limit and a random stream, and return notes.
- **FR-002**: Every anchor MUST appear in the result with its start, length, pitch and velocity unchanged; beat cells
  that overlap an anchor are cut so that only their free parts remain.
- **FR-003**: Every interval between neighbouring notes MUST be at most the leap limit, and every pitch MUST lie in
  [low, high].
- **FR-004**: Free notes MUST follow the MG-222 grid rules (strong beats on chord tones, else the scale), with the
  single retry of the Clarifications.
- **FR-005**: Refusals: `melody.anchor_out_of_range`, `melody.anchor_overlap`, `melody.anchor_invalid`,
  `melody.anchor_infeasible`; nothing is generated on a refusal.
- **FR-006**: Deterministic for the same input, anchors and stream; the existing search_* strategies stay
  byte-identical.
- **FR-007**: Qt-free core, offline.

### Key Entities

- **Anchor**: start tick, length in ticks, MIDI pitch, velocity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of anchors kept at their time and pitch in the test scenarios.
- **SC-002**: 0 intervals above the leap limit and 0 pitches outside the register.
- **SC-003**: Every planted refusal gives its code.

## Assumptions

- Exposing anchors in MGL, the studio commands or MCP is outside this lane and is requested.
- Tests are written and compiled, not run (owner direction 2026-12-12).

## Dependencies

- MG-222 constrained melody search (`src/generators/melody_search.cpp`).
- MGL/CLI/MCP lanes for the user-facing anchor input; lead for audit rows.
