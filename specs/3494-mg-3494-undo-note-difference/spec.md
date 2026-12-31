# Feature Specification: MG-3494 Note difference after reject or undo

**Feature Branch**: `feat/spec-ahead-4` (spec directory `3494-mg-3494-undo-note-difference`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-3494 (clause of MG-1060 its work did not cover). AC-1: after a reject or undo the
difference lists added, removed and changed notes with their ids; a rejected change without effect shows an empty list.
AC-2: the list equals a comparison of the two revisions made by separate code."

**Builds on**: MG-1060 (reject and undo restore the exact old revision, pass), MG-498 (labelled note diff), MG-383
(version diff). Source CX007-0011. MG-1060 is not reopened.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323).

- Q: Is the difference stored with the undo or computed when asked? → A: Computed when asked from the two stored
  versions; nothing new is stored, so stored songs replay unchanged and older versions give their difference too.
- Q: Which note fields make a note "changed"? → A: Track, start, pitch, duration and velocity (the fields a person sees
  in the roll). A note whose only change is its articulation, release velocity or motif tag is not listed here (the version comparison of
  MG-383 reports it); the separate comparison in the tests applies the same five fields.
- Q: Which two versions does an undo compare? → A: The version the undo started from (the head just before it) and the
  version the undo wrote (the restored head); for redo the same, in its direction.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - After undo I see exactly which notes came back or went away (Priority: P1)

The musician accepted a regenerated bass part, then undid it. Next to the undo the studio lists every note the undo
added back, removed and changed, each with its note id, so the person can trust that the song is the old one again.

**Why this priority**: MG-1060 proves the hashes match, but a person sees no note-level account of what the undo did.

**Independent Test**: A song, an accepted proposal, then undo; the listed difference is compared with a comparison of
the two versions (the head before the undo and the head after it) made by separate code. Planted: a list that leaves
out one changed note must fail the comparison.

**Acceptance Scenarios**:

1. **Given** an accepted proposal that changed, added and removed notes, **When** the person undoes it, **Then** the
   list shows every added, removed and changed note with its id, and nothing else.
2. **Given** the same undo, **When** the list is compared with the separate comparison of the two versions, **Then**
   they are equal (same ids in each of added, removed, changed).

---

### User Story 2 - After reject I see what was turned down, and nothing for an empty proposal (Priority: P1)

The musician rejects a pending proposal. The list shows the notes the proposal would have added, removed or changed,
marked as not applied; the song itself is unchanged. A proposal that changes nothing shows an empty list.

**Why this priority**: The acceptance names the reject case and the empty case explicitly.

**Independent Test**: Reject a proposal with changes and one identical to its base; compare each list with the
separate comparison of the base and the proposal's result. Planted: a non-empty list for the identical proposal fails.

**Acceptance Scenarios**:

1. **Given** a pending proposal with changes, **When** it is rejected, **Then** the list equals the separate comparison
   of its base and its result, and the stored song is unchanged.
2. **Given** a pending proposal whose result equals its base, **When** it is rejected, **Then** the list is empty.

### Edge Cases

- Undo of a version that only changed locks or song settings: the note list is empty (lock and setting changes are
  reported by MG-383, not here).
- A note whose start or track changed counts as changed, not as removed plus added.
- A note whose only change is its articulation, release velocity or motif tag: not listed (see Clarifications).
- A note that was made again with a new id and equal content: one removed and one added id, because the list is by id.
- Reject all: one list per proposal, in proposal order.
- A version with no earlier version (the first version of a song): refused with a clear code; there is nothing to
  compare.
- Asking for the reject list of a proposal that is still pending, accepted or stale: refused with a clear code (the
  list belongs to a reject).
- Redo: the list is the reverse of the undo's (added and removed swapped, same changed ids).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: After an undo, the product MUST give the note difference between the head before and the head after:
  added, removed and changed note ids, each list sorted by id.
- **FR-002**: After a reject, the product MUST give the note difference between the proposal's base and its result,
  marked not applied; the stored song MUST stay unchanged.
- **FR-003**: A rejected proposal whose result equals its base MUST give an empty list.
- **FR-004**: A changed note is one whose id is on both sides with any of track, start, pitch, duration or velocity
  different.
- **FR-005**: The acceptance tests MUST compare each list with a comparison of the same two versions made by separate
  code (one that shares no difference code with the product's list: the existing whole-version comparison). Each of the five fields changes alone in one note, so a list built from other fields fails.
- **FR-007**: Nothing new is stored; the difference is computed from the two stored versions when asked.
- **FR-006**: Reading the difference writes nothing and contacts no provider; it runs without the studio window.

### Key Entities

- **Note difference**: three lists of note ids (added, removed, changed) plus the action (undo, redo, reject) and the
  two versions compared.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of test cases the list equals the separate comparison.
- **SC-002**: 100% of empty proposals give an empty list.
- **SC-003**: 0 writes to the song from reading a difference.

## Assumptions

- Library part: no command, tool or window calls these functions yet. A person's way in is MG-5376 (`studio revision show` for an undo or
  redo, `studio proposals reject` for a proposal).
- The studio's display of the list beside the undo or reject is a split for the studio window slot; this feature gives
  the values (and a command-line form if one already lists undo results).

## Notes

- Size: about 2 h, core only.
