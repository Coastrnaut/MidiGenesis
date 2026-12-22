# Feature Specification: A region merge names what only partly overlaps the region

**Feature Branch**: `feat/spec-ahead-4`
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-1626 (CAP-0227 AC-1): detecting an alternative that overlaps a part section finds partial-region matches
and never truncates silently. Test backlog.cap_0227.ac01_partial_overlap_detected.

**Smallest testable reading** (the ledger text is short; the source table is no longer in the tree): when a person merges
bars of an alternative into the song (a region merge, MG-384), an item the alternative changed that only partly overlaps
the region (it starts before the region and still sounds or lasts inside it) is found and named; an item that starts in
the region and lasts past its end is taken whole. Nothing is cut at the region edges and nothing is left out without
being named.

**On main today**: a note, chord or section is in a region merge only when it starts inside the region on some side
(src/workspace/selective_merge.cpp:657-665, 699, 710). An item that starts before the region and sounds into it is
ignored without any word: the person does not learn that part of the alternative's change in their bars was not brought.
Items that start inside are taken whole (not cut).

## Clarifications

### Session 2026-12-22

Answered with documented, reversible defaults (no owner question needed).

- Q: Should a partly overlapping item be brought in automatically? â†’ A: No: bringing it would change music outside the
  chosen bars; it is named and left out, and the person can widen the region
- Q: What is a note's sounding span? â†’ A: From its start for its length, at least 1 tick (the region-lock rule,
  MG-443); a chord lasts its duration; a section lasts its bars
- Q: Should a conflict be raised instead of a left-out entry? â†’ A: No: a conflict blocks the commit; a left-out entry
  informs without blocking, as for the song-wide parts (MG-3563)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Learn what overlaps the region only partly (Priority: P1)

A musician merges bars 5-8 of an alternative into the song. In the alternative, a held note starting in bar 4 was
changed and sounds into bar 5, and a chord starting in bar 4 lasts into bar 5. The staged merge names both as partly
overlapping and left out, so the musician can widen the region if they want them.

**Independent Test**: planted songs with such a note, chord and section; the staged region merge names each as a
partial overlap; nothing else changes.

**Acceptance Scenarios**:
1. **Given** a changed note starting before the region and sounding into it, **When** the merge is staged, **Then** it
   is named "partial overlap" and the song keeps its current note.
2. **Given** a changed chord and a changed section that start before the region and last into it (chords and sections
   in scope), **When** the merge is staged, **Then** each is named "partial overlap".
3. **Given** a changed note starting inside the region and lasting past its end, **When** the merge is staged and
   committed, **Then** it is taken with its whole length (not cut at the region end).
4. **Given** an unchanged item that overlaps the region, **When** the merge is staged, **Then** it is not named.

### Edge Cases

- A note whose start moved from before the region into it: it is in the region (starts inside on one side), as today.
- A note on a track outside the merge's chosen tracks: not named (not in scope).
- A whole-song merge (no region): nothing can partly overlap; nothing new is named.
- A partly overlapping item that is also locked in the current version: named once, as partial overlap.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A staged region merge MUST name every note, chord (when chords are in scope) and section (when sections are
  in scope) that the alternative changed (it differs from the current version), that is in scope by track, that starts
  before the region on every side, and whose sounding span overlaps the region on some side.
- **FR-002**: Each such item MUST be named with its part ("note:<id>", "chord:<start tick>", "section:<start bar>") and
  the reason "partial_overlap", in the list of parts the merge leaves out, which the merge result already shows.
- **FR-003**: Items that start inside the region MUST keep being taken whole: their length is never cut at the region end.
- **FR-004**: The rest of the staged merge (what is taken, conflicts, renumbering) MUST be unchanged; committed merges and
  stored versions replay unchanged.

### Key Entities

- **Partial overlap**: an item left out of a region merge because it starts before the region; named with its part and
  the reason.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted merge, 3 of 3 partly overlapping changed items (note, chord, section) are named and 0
  unchanged overlapping items are named.
- **SC-002**: A note starting inside the region and lasting 2 bars past it keeps 100% of its length after commit.
- **SC-003**: The staged merge without partly overlapping items is identical to today's.

## Assumptions

- Song kinds: workspace songs (region merges exist only there); a classic `.mgproj` song has no alternatives to merge.
- Offline; no provider calls or spend; no metric registry rows; no metric meaning changes.
- The studio's merge view already lists the parts left out (MG-3563); the new reason needs a plain sentence there,
  delivered by the studio window slot if its text table needs an entry.
- No real artist or song names in fixtures.
