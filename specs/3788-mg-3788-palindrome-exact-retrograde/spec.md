# Feature Specification: Exact retrograde for the palindrome engine

**Feature Branch**: `feat/g-engines-2` (spec folder `specs/3788-mg-3788-palindrome-exact-retrograde`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3788 (moved from MG-2121 AC-4 by the lead split of 2026-12-20; source CAP-0504). AC-1: "The palindrome
engine makes the second half the exact retrograde of the first half, notes and durations both." Test
`backlog.cap_0504.ac04_exact_retrograde_palindrome` [fail: the second half reverses pitches but not durations].

**Background**: the palindrome engine (`ra_reversible_palindrome`, "Reversible palindrome") mirrors the order of its
automaton generations bar by bar: the second half replays the first half's bar patterns in reverse bar order, but each
bar still runs forward and its pitches are the chord tones at the new time. The second half is therefore not the
note-by-note retrograde of the first.

**Predecessor**: MG-2121 (same group branch, not yet recorded); this feature does not use its content.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is the recommended reversible default (owner rule 2026-12-04).

- Q: Which notes belong to the first half when a note crosses the middle of the span? → A: A note belongs to the first half when its midpoint is at or before the middle (2s + d <= span); a note whose midpoint is exactly the middle is its own mirror and appears once; first-half notes are kept, their mirrors replace everything else.
- Q: Is the first half drawn exactly as today before mirroring? → A: Yes, the automaton and its seed draws are unchanged; only the second half is replaced by the mirror.
- Q: Should the second half's pitches be re-fitted to the chords at their new time? → A: No; an exact retrograde keeps the pitches (the chord fit of the second half is the trade-off of choosing 1).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A palindrome that reads the same backwards (Priority: P1)

A musician or an AI agent asks the palindrome engine for an exact retrograde. The second half plays the first half's
notes in reverse order: the last note of the first half comes first, each note keeps its pitch, length and loudness,
and the gaps between notes are mirrored too, so the whole passage reads the same forwards and backwards.

**Why this priority**: it is the whole criterion.

**Independent Test**: render the engine with the exact retrograde on, mirror every note of the first half around the
middle of the span, and compare with the second half note for note.

**Acceptance Scenarios**:

1. **Given** the exact retrograde on, **When** the engine renders on the catalogue fixture, **Then** for every
   first-half note there is a second-half note whose end is as far before the span end as the original's start is
   after the span start, with the same pitch, length and velocity, and the second half has no other notes.
2. **Given** the exact retrograde on and different note lengths in the first half (planted), **When** the retrograde is
   formed, **Then** lengths are mirrored with their notes (a long-short opening becomes a short-long ending).
3. **Given** the exact retrograde on and an odd number of bars (three), **When** the engine renders, **Then** the
   middle falls inside the centre bar and every first-half note still has its exact mirror. (The engine's half-beat grid
   always has an even number of steps, so a note centred exactly on the middle is exercised by a planted line: **Given**
   a planted note whose midpoint is the middle, **When** the retrograde is formed, **Then** it appears once.)
4. **Given** the exact retrograde off or not set, **When** the engine renders, **Then** the output equals today's.
5. **Given** a value outside 0..1 or a fraction, **When** it is used, **Then** it is refused (registry range check;
   whole-number check of the shared parameter check).

### Edge Cases

- A first half with no notes: the second half has no notes (the automaton seeds at least one live cell, so this is
  planted only).
- Two bars (the engine minimum): the first bar's notes are mirrored into the second.
- Engine version (1) and seed policy are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The palindrome engine MUST offer a whole-number opt-in parameter `exact_retrograde` (0..1, default 0).
- **FR-002**: With 0 the output MUST be today's output, unchanged.
- **FR-003**: With 1 the second half MUST be the exact retrograde of the first half: every first-half note starting at
  offset s with length d appears again starting at offset (span - s - d), with the same pitch, length and velocity;
  first-half notes are those with 2s + d <= span; every other note is replaced by these mirrors.
- **FR-004**: A note whose midpoint is exactly the middle of the span MUST appear once (it is its own mirror).
- **FR-005**: The mirror operation MUST keep durations with their notes, so it holds for any note lengths, not only
  equal ones (planted check).
- **FR-006**: The engine catalogue (parameter list, contracts, verification matrix, strategies page) MUST list the
  parameter; the default fingerprint and the version stay unchanged.
- **FR-007**: A Qt-free check registered as `backlog.cap_0504.ac04_exact_retrograde_palindrome` MUST cover FR-001..FR-005
  and fail when durations are not reversed with their notes.
- **FR-008**: No CHART metric change; the core stays Qt-free.

### Key Entities

- **Span**: the rendered bars, from span start to span end.
- **First half**: notes whose midpoint is at or before the middle of the span; **second half**: their mirrors.
- **Mirror of a note**: start (span - s - d), same length, pitch and velocity.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of first-half notes have their exact mirror in the second half, and the second half holds nothing
  else, on the catalogue fixture (8 bars) and on a three-bar input.
- **SC-002**: The planted mixed-length line is mirrored with its lengths (100% of notes).
- **SC-003**: The default output fingerprint is unchanged.
- **SC-004**: Invalid values are refused in 100% of planted cases.

## Assumptions

- "Notes and durations both" means pitch, length and position mirrored together; velocity is kept as well.
- The bar-order mirror of today's default stays available (value 0).

## Dependencies

- MG-239 reaction-automata engines, MG-621 opt-in whole-number parameters, catalogue snapshots (MG-3611/3615/3616).
