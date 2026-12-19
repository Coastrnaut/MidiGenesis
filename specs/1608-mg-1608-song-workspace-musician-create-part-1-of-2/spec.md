# Feature Specification: Apply exactly what was previewed

**Feature Branch**: `feat/w1-g006-workspace`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-1608 (ledger AC-1): "Applying a previewed strategy candidate commits exactly the previewed notes, and
dismissing it leaves the song unchanged. Test backlog.cap_0223.ac01_apply_equals_preview [fail: The commit regenerates and
differs from the preview, or dismiss still writes a version.]"

A "strategy candidate" is the result of previewing one generator strategy (with its parameters, seed, role and bars) in the
studio's Generators panel. The person hears and reads the preview, then either applies it to the song or dismisses it.

## Clarifications

### Session 2026-12-18

Answered with documented, reversible defaults (no owner question needed).

- Q: Should apply re-run the strategy when the preview is old? → A: Never; it writes the stored preview notes or refuses (`preview.differs`, or stale when the song changed).
- Q: Does a preview that would lose notes get trimmed silently or refused? → A: Refused with the number of notes that would be dropped or shortened; the person previews again.
- Q: Which kind of version does an apply store in a workspace? → A: One version made by the person, prepared against the version the preview was made from (stale rule of the workspace).
- Q: Does dismiss record a 'rejected' decision? → A: No; dismiss writes nothing at all (the preview was never part of the song).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I heard is what I get (Priority: P1)

A musician previews a bass strategy for bars 9-16, likes it and applies it. The song now holds exactly the notes of the
preview in those bars: same starts, lengths, pitches and velocities, and the same number of notes.

**Why this priority**: if applying re-runs the strategy, or quietly drops or shortens notes, the person keeps something they
never heard.

**Independent Test**: preview a strategy on a song, apply it, read the stored version and compare its notes in the region
with the preview's notes.

**Acceptance Scenarios**:

1. **Given** a preview of a strategy for a region of a song, **When** the person applies it, **Then** one new version is
   stored and the target track's new notes in that region equal the previewed notes one for one (start, length, pitch,
   velocity), and nothing outside the region or on other tracks changes.
2. **Given** a preview whose notes cannot all be placed as previewed (a note would be dropped or shortened at the region
   end), **When** the person applies it, **Then** nothing is stored and the message says how many notes would differ, so
   the person can preview again.
3. **Given** a preview made against one version of the song, **When** the song has changed since then and the person
   applies it, **Then** nothing is stored and the message says the song changed after the preview.

### User Story 2 - Dismiss changes nothing (Priority: P1)

The musician dismisses a preview they do not like. The song, its history and its saved records are exactly as before.

**Why this priority**: a dismissed idea must never leave a trace in the song's history.

**Independent Test**: count versions and records and hash the song before and after a dismiss.

**Acceptance Scenarios**:

1. **Given** a preview, **When** the person dismisses it, **Then** no version, decision or event is written and the song's
   content is byte-identical.
2. **Given** a dismissed preview, **When** the person tries to apply, **Then** the apply is refused (there is nothing to
   apply) and nothing is written.

### Edge Cases

- The preview is empty (the strategy produced no notes): applying clears the region's unlocked notes of the target track
  and stores that, as previewed; the message says 0 notes.
- The region holds locked notes: they stay; the previewed notes are added beside them (the preview never replaces a
  locked note).
- The target track is locked: refused as before, nothing stored.
- The person chose another target track after previewing: the notes are the previewed ones, written to that track.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Applying a preview MUST write the preview's own notes, never notes produced by running the strategy again.
- **FR-002**: After an apply, the notes added to the target track in the region MUST equal the previewed notes one for one
  (start, length, pitch, velocity); otherwise the apply MUST be refused with the code `preview.differs` and a message giving
  the number of notes that would be dropped or shortened, and nothing is stored.
- **FR-003**: In a song workspace the apply MUST be one version prepared against the version the preview was made from; a
  song that changed since the preview MUST be refused as stale and nothing is stored.
- **FR-004**: Dismissing a preview MUST write nothing: no version, decision, event or checkpoint, and the song content MUST
  stay byte-identical.
- **FR-005**: After a dismiss, apply MUST be refused with `ws.preview.none` because there is no preview; nothing is stored.
- **FR-006**: The studio Generators panel MUST use the same exact-apply rule, so the studio and the test share one rule.
- **FR-007**: A refused apply MUST keep the preview, so the person can preview again, apply after a fix or dismiss it.
- **FR-008**: A preview made for one branch MUST NOT be applied to another branch (refused with `ws.bridge.branch`, nothing
  stored), even when both branches have the same head.

### Key Entities

- **Preview**: the strategy, parameters, seed, role, region and the resulting notes, plus the version it was made from.
- **Applied version**: the one version holding the song with the previewed notes in the region.

## Success Criteria *(mandatory)*

- **SC-001**: In the acceptance test, 100% of applied previews (several strategies, seeds and regions) store notes equal to
  the preview, and 0 applies store a version that differs from its preview.
- **SC-002**: 0 versions, decisions or events are written by any dismiss.
- **SC-003**: Every refused apply (differs, stale, dismissed) stores nothing.

## Assumptions

- Comparison is by note fields (start, length, pitch, velocity); note ids are new for added notes, as for every apply.
- Locked notes and locks keep their existing rules (pipeline apply and workspace lock checks).
- The preview itself, its seed handling and the candidate A/B comparison are unchanged (MG-256).
