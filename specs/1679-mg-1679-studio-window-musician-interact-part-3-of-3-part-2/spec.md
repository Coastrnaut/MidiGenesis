# Feature Specification: Energy target candidate (generation energy)

**Feature Branch**: `feat/g-studio-window`
**Created**: 2026-12-20
**Status**: Draft
**Input**: MG-1679 (CAP-0242 AC-2): "Requesting a higher section energy produces a candidate whose measured section energy
is higher than the current one." Acceptance test `backlog.cap_0242.ac02_energy_target_candidate` (fails when the
candidate's measured energy is equal or lower).

## Context

The Energy curve panel lets the musician raise a section's energy target and press "Request generation". Today the
request is only announced ("Nothing has been generated yet."); nothing answers it. Measured energy of a bar is the
number of note onsets per quarter note times their mean velocity (out of 127), shown relative to the song's busiest
bar; a section's measured energy is the mean over its bars.

## Clarifications

### Session 2026-12-20

- Q: Where is the candidate shown: a new dialog or inside the Energy curve panel? → A: A small non-modal "Energy candidate" box
  opened beside the panel (one at a time; a new request replaces it), so the panel file stays unchanged.
- Q: Does the candidate aim exactly at the target or as high as possible? → A: It aims at the target, never passes the
  busiest-bar cap, and is accepted whenever it is strictly above the current measured energy (it may fall short of the
  target; the box then says "reached X of target Y").
- Q: Which section value is compared: the mean of its bars' relative values or of raw values? → A: The mean of the
  bars' relative values on the song's scale before the change (the values the Energy curve shows).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Ask for more energy and get a louder, busier section to choose (Priority: P1)

The musician raises the chorus target above its measured energy and presses "Request generation". The studio makes a
candidate offline in which only the chorus is played harder (higher velocities) and, when that is not enough, busier
(some notes split into two onsets). The panel shows the chorus's measured energy now and in the candidate. The musician
accepts it (one undo step) or discards it (the song is unchanged).

**Why this priority**: it is the whole acceptance criterion; without it the request button does nothing.

**Independent Test**: a fixture song with an unlocked quiet section; request a higher target; the candidate's measured
section energy is higher than the current one; accept changes the song in one undo step; discard leaves it unchanged.

**Acceptance Scenarios**:

1. **Given** a section whose target is above its measured energy, **When** the musician requests generation, **Then**
   a candidate is shown with the section's measured energy before and after, and after > before.
2. **Given** a shown candidate, **When** the musician accepts, **Then** the song becomes the candidate in one undo step
   and the energy curve shows the new measured values.
3. **Given** a shown candidate, **When** the musician discards it, **Then** the song is unchanged and no undo step is
   added.
4. **Given** a shown candidate, **When** the song changed after it was made, **Then** accepting is refused with "The
   song changed since this candidate was made; request it again." and the song keeps its current state.

### User Story 2 - Clear refusals (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a target not above the measured energy, **When** requested, **Then** no candidate is made and the panel
   says "The target is not above the measured energy; nothing to raise."
2. **Given** a section with no notes the studio may change (empty, or every note on a locked track, a locked note or a
   region lock), **When** requested, **Then** it says "No notes in this section can be changed."
3. **Given** a locked section, **When** requested, **Then** the existing refusal "section '<label>' is locked" stays.
4. **Given** notes already at the maximum velocity and as busy as the busiest bar allows, **When** requested, **Then**
   it says "This section cannot get louder or busier without changing the energy scale."

### Edge Cases

- No bar of the candidate is raised above the song's busiest bar before the change, so the relative scale (and every
  other section's measured value) stays the same.
- Notes outside the section's bars, locked tracks, locked notes and region-locked notes are byte-identical in the
  candidate; a lock check of the candidate against the song finds no violation.
- Very short notes (under one eighth note) are not split.
- Drums are changed like any other unlocked track (velocity and splits).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Requesting generation for a section with target above its measured energy MUST produce, offline and
  without any provider, a candidate song in which only notes starting inside the section's bars on unlocked tracks,
  not locked and not under a region lock, change.
- **FR-002**: The candidate MUST raise velocities first (each changeable note scaled by one common factor, capped at
  127) and, only when velocity alone cannot reach the target, split changeable notes at least one eighth note long into
  two halves of the same pitch and velocity, longest notes first.
- **FR-003**: No bar's measured value in the candidate MAY exceed the song's busiest bar before the change, so the
  relative scale stays the same; the candidate aims at the target and stops at that cap.
- **FR-004**: The candidate's measured section energy MUST be strictly higher than the current one; otherwise no
  candidate is offered and the refusal of User Story 2 scenario 4 is shown.
- **FR-005**: The Energy candidate box MUST show the section label, the measured energy now and in the candidate (two decimals, on the
  0-1 relative scale), the target (with "reached X of target Y" when short of it), and Accept and Discard buttons, each reachable by keyboard and named for screen
  readers.
- **FR-006**: Accept MUST apply the candidate as one undo step labelled "Energy candidate: <section>", and MUST be
  refused, leaving the song unchanged, when the song changed since the candidate was made.
- **FR-007**: Discard MUST leave the song and the undo history unchanged.
- **FR-008**: Refusals MUST use the texts of User Story 2.

### Key Entities

- **Energy candidate**: section index and label, measured energy before and after, target, candidate song, and the
  song fingerprint it was made from.

## Success Criteria *(mandatory)*

- **SC-001**: For a fixture section requested above its measured energy, the candidate's measured section energy is
  higher than the current one (strictly), and every other section's measured value is unchanged.
- **SC-002**: Accept adds exactly one undo step; Discard adds none; a stale accept is refused.
- **SC-003**: `backlog.cap_0242.ac02_energy_target_candidate` passes offscreen.

## Assumptions

- The candidate is a deterministic offline transformation, not an AI generation; AI-made candidates stay with the
  existing AI paths.
- "Measured energy" is the existing evaluation-view measure (MG-276) used by the Energy curve panel.
- Region locks and locked sections are honoured through the existing lock check.
- No new menu command: the existing "Request generation" button in the Energy curve panel triggers it.
