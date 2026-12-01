# Feature Specification: MG-516 Track mixer

**Feature Branch**: `516-mg-516-track-mixer`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-516 Track mixer: Mute/solo, volume/pan and optional preview-only controls with clear export meaning. Acceptance: MIDI vs playback preferences distinct, correct solo behavior."

**Dependency and workspace seam**: This feature depends on MG-515 (done in this branch) and on the shared transport (MG-512). The values that belong to the song go through the existing `StudioDocument` undo path as one step each. The workspace bridge (MG-327) will commit the same mutations as revisions. Preview-only values stay outside the song.

## Clarifications

### Session 2026-11-30

These were resolved autonomously as documented, reversible defaults (worktree agent rules). None of them is an owner approval.

- Q: Should solo be exclusive (a new solo clears the others) like Live's default? → A: No. Several solos combine (Live's multi-solo mode, S485 18.1). Exclusive solo can be a later preference. The combining rule is the existing MG-097 render rule, so previews stay unchanged.
- Q: Does mute win over solo? → A: Yes. Mute silences a track even when it is soloed. This is the existing render rule (S485: the track activator controls whether a track is heard).
- Q: How is a preview trim applied? → A: As a velocity scale in the preview render copy (10^(dB/20), clamped 1..127). This works with both instrument sources and is never saved. Velocity also changes timbre on some SoundFonts, and the legend notes the trim is an approximation.
- Q: Are the existing track panel mute/solo boxes kept? → A: Yes. Both act on the same song flags through the same undo path. The mixer is the full view, and no feature is removed.
- Q: Are preview-only values persisted? → A: No. They are session-only, and the reset button clears them.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Solo and mute behave as musicians expect (Priority: P1)

The musician solos the bass to hear it alone, solos the drums too and hears both, and mutes one of the soloed tracks to silence it. Every track shows in words whether it is heard and why: audible, muted, preview mute, another track is soloed, or no notes. Colour is never the only cue.

**Why this priority**: The acceptance gate requires correct solo behaviour.

**Independent Test**: Over the truth table of mute and solo for three tracks, the audible set equals "not muted and (no solo anywhere or soloed)". A render with a solo equals the render with every other track muted.

**Acceptance Scenarios**:

1. **Given** no solo, **When** one track is muted, **Then** every other track is audible.
2. **Given** two tracks soloed, **When** played, **Then** exactly those two are audible.
3. **Given** a soloed track that is also muted, **When** played, **Then** it is silent: mute wins over solo.

---

### User Story 2 - Know what reaches the exported MIDI (Priority: P1)

The mixer shows two kinds of values and says which is which. MIDI volume (controller 7) and MIDI pan (controller 10) at the start of the track are part of the song. They are written into the exported MIDI and are undoable. Mute and solo are part of the song as playback flags: saved and undoable, respected by previews. Standard MIDI export keeps every track, and production MIDI export drops muted tracks only when its "exclude muted" option is chosen. A preview-only trim (dB) and a preview mute change only what is heard on this computer. They are never saved in the song and never exported.

**Independent Test**: Set MIDI volume 100 and a preview trim of −12 dB on a track. The exported MIDI contains controller 7 = 100 and nothing about the trim. The saved project does not contain the trim. Undo removes the MIDI volume and leaves the trim.

---

### User Story 3 - Hear the mix while playing (Priority: P2)

Changing any mixer value that affects sound marks the song audio in the shared transport as out of date, so the next Play renders with the new mix. The preview render applies the preview-only values. MIDI volume and pan are rendered by FluidSynth. The original oscillator does not interpret controllers, and the legend says so.

### Edge Cases

- A locked track: MIDI volume and pan are refused (they are track content). Mute and solo stay available (monitoring, not content).
- A value of "not set" removes the controller, so the exported MIDI has no CC7 or CC10 for that track.
- A track with no notes is shown as "No notes".
- Preview values of tracks that no longer exist are dropped.
- Everything preview-muted: Play reports that there is nothing to preview.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audible rule MUST be: not muted, not preview-muted, and (no soloed track or this track soloed). Several soloed tracks are all audible, and mute wins over solo.
- **FR-002**: Mute, solo, MIDI volume and MIDI pan MUST be song values changed as one undo step each, saved with the project.
- **FR-003**: MIDI volume and pan MUST be stored as controller 7 and controller 10 at the track start, and appear in exported MIDI. "Not set" removes them.
- **FR-004**: Preview trim (−24..+12 dB) and preview mute MUST never be written to the song, the project file or any export, and MUST NOT create undo steps.
- **FR-005**: The mixer MUST state in words the audibility of every track and the export meaning of each control (legend and column titles).
- **FR-006**: Any mixer change that affects sound MUST invalidate song audio in the shared transport, and the next Play MUST render with the preview mix applied.
- **FR-007**: The audible rule, the controller edits and the preview-mix application MUST be Qt-free.
- **FR-008**: Every control MUST have an accessible name. Spin boxes commit one value per edit (not per keystroke).

### Key Entities

- **Song mix values**: per track mute, solo, CC7 and CC10 at tick 0.
- **Preview mix**: per track trim (dB) and preview mute, plus a stable key used to decide whether rendered audio is current.
- **Audibility**: audible, muted, preview muted, soloed elsewhere or empty.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 64 mute/solo combinations of three tracks give the expected audible set. A solo render is sample-identical to the equivalent mute render.
- **SC-002**: The exported MIDI contains exactly the set controller values. Preview-only values produce 0 differences in the exported MIDI and in the saved project.
- **SC-003**: Each song value change adds exactly one undo step, and each preview-only change adds none.
- **SC-004**: 100% of the mixer controls have accessible names, and the UX inventory and capability map pass.

## Assumptions

- The original oscillator's built-in stereo spread stays unchanged. Emulating CC7 and CC10 in it would change existing render outputs (non-goal).
- Preview-only values live for the session (not persisted). A later preference feature may persist them per user.
- Non-goals: meters (MG-517), automation lanes, sends and effects, and per-track audio output routing.
