# Feature Specification: Arrangement additions around the timeline

**Feature Branch**: `feat/g-pianoroll-3`

**Created**: 2026-12-21

**Status**: Draft

**Input**: ledger MG-2967. AC-1: section inspector preview-then-commit, track manager, harmony/motif lanes, energy curve;
section inspector, track manager, harmony lane, motif lane, energy curve not covered by MG-109 [r8_covered R-IDEA-6229].

## Background: what exists

MG-109 is the timeline: exact pixel-to-tick mapping and bar selection. The five named additions were built by later features
and are docked in the studio window. Each has a test on a panel made by that test; none is tested where the musician
meets it, in the window with the timeline and the piano roll beside it.

| Named addition | Built by | Existing tests |
|---|---|---|
| Section inspector, preview then commit | MG-437 | `core.section_edit`, `test_section_edit_panel`, `test_responsive_layout` |
| Track manager | MG-438 | `core.track_ops`, `test_track_manager_panel` |
| Harmony lane | MG-439 | `core.harmony_lane`, `test_harmony_lane_panel` |
| Motif lane | MG-440 | `core.motif_lane`, `test_motif_lane_panel` |
| Energy curve | MG-441, MG-1679 | `core.energy_curve`, `test_energy_curve_panel`, `test_energy_candidate` |

Two links to the timeline are missing in the window:

- A section activated on the timeline is not the section of the inspector. MG-3834 repairs this in the same group.
- An occurrence chosen in the motif lane is announced ("so other views can show it", MG-440 story 1), but no view listens.

The capability map still says "not docked yet" for four of the five panels, although MG-395 docked them.

## Clarifications

### Session 2026-12-21 (autonomous defaults, recorded as reversible lead decisions)

- Q: Is anything built again? → A: no; what exists is accepted by a check in the window, and only the missing link and the
  wrong map rows are new.
- Q: What does choosing a motif occurrence do? → A: its track becomes the active track and its exact time range becomes the
  shared range that the timeline shows; it selects no notes, moves no playhead and changes no song.
- Q: What if the occurrence no longer exists because the song changed? → A: the lane is rebuilt after each change, so only
  current rows can be chosen; a range that cannot be made is ignored and the earlier selection stays.
- Q: Does choosing an occurrence bring it into view when it lies outside the visible bars? → A: no; the view stays, and
  Shift+F on the timeline fits the shared range (existing key).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Change the arrangement with a look first (Priority: P1)

In the studio window the musician chooses a section on the timeline, previews a change to it in the section inspector and
commits it; renames and moves a track in the track manager; changes a chord in the harmony lane; sets an energy target.

**Independent Test**: the window checks for section inspector, track manager, harmony lane and energy curve.

**Acceptance Scenarios**:

1. **Given** a section activated on the timeline, **When** the musician previews duplicating it, **Then** the inspector shows
   the result and the song is unchanged; Commit gives exactly the preview as one undo step, and Undo the exact song.
2. **Given** the track manager, **When** a track is renamed and moved up, **Then** each is one undo step, the timeline shows the
   new name and order, and the track keeps its identity.
3. **Given** a chord in the harmony lane, **When** a new symbol is previewed, **Then** nothing changes; Commit is one undo step
   that changes that chord and no note.
4. **Given** the energy curve, **When** a section's target is set, **Then** one undo step changes only that target, and the
   curve shows the target beside the measured value.

### User Story 2 - Find where a motif occurs (Priority: P2)

The musician reads the motif lane, chooses an occurrence and sees it on the timeline.

**Acceptance Scenarios**:

1. **Given** a song with a stored motif placed twice, **When** the lane is read, **Then** both occurrences are listed with bar,
   beat and relation in words.
2. **Given** the lane, **When** an occurrence is chosen with the arrow keys, **Then** its track is the active track, the shared
   range is exactly the occurrence's time range on that track, and the song is unchanged.

### Edge Cases

- A locked section, track or chord refuses the change with a reason and leaves the song as it was (existing panel tests).
- The song changes while a preview is shown: the preview is dropped (existing panel tests).
- The chosen occurrence lies outside the visible bars: the view does not jump; Shift+F on the timeline brings it into view.
- A song without motifs: the lane says so and choosing its line selects nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The section inspector in the window MUST take the section activated on the timeline, show the exact result
  before any change, and commit exactly that result as one undo step.
- **FR-002**: The track manager in the window MUST rename and move tracks as one undo step each, keep their identities, and
  the timeline MUST show the result.
- **FR-003**: The harmony lane in the window MUST list the chords by bar and beat and change a chord only at Commit, as one
  undo step.
- **FR-004**: The motif lane in the window MUST list each stored motif's occurrences, and choosing one MUST make its track
  active and its exact time range the shared range.
- **FR-005**: The energy curve in the window MUST show target and measured energy per section and set a target as one undo
  step that changes nothing else.
- **FR-006**: The capability map MUST name the real place of the panels of FR-002 to FR-005.
- **FR-007**: Every action MUST work from the keyboard, and every control MUST have an accessible name.

## Success Criteria *(mandatory)*

- **SC-001**: Five named checks, one per addition of AC-1, pass in the studio window, offline.
- **SC-002**: With each addition switched off or its link removed in the program, its own check fails.
- **SC-003**: The capability check reports 0 orphans, and no row of the five panels says "not docked yet".

## Assumptions

- Studio 2.0 window, Professional level, Arrange workspace. MG-3834 is in the same group.

## Out of Scope

- New section operations, chord analysis, motif detection or energy measures; sound; human judgement.
