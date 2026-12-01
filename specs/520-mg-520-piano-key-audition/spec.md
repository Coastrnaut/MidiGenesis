# Feature Specification: MG-520 Piano key audition

**Feature Branch**: `520-mg-520-piano-key-audition`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-520 Piano key audition: Play clicked note through active instrument and stop on release. Acceptance: No stuck notes on focus loss or cancel."

**Dependency and seams**: Depends on MG-519 (streaming preview), MG-518 (render cache), MG-512 (one shared transport) and MG-514/515 (instrument source and GM instruments). The studio's legacy piano roll has no keyboard strip and the MG-407 layered roll widget is not yet in the studio; this feature adds one reusable keyboard strip beside the piano roll that can follow either roll's pitch mapping. Auditioning never edits the song.

## Clarifications

### Session 2026-11-30

Resolved autonomously as documented, reversible defaults (worktree agent rules). None is an owner approval.

- Q: Does a key audition share the transport owner with other previews? → A: Yes. It uses the existing instrument-preview owner with the label "key audition" (MG-512 single owner; the MG-515 browser does the same). It preempts the song, which pauses at its position. Mixing an audition over playback is out of scope.
- Q: Where does the keyboard live? → A: As a strip beside the studio piano roll, following that roll's rows. Neither the legacy roll nor the MG-407 layered roll had a keyboard area, so the strip also accepts a layered-roll viewport mapping, which is tested even though the layered roll is not yet in the studio.
- Q: What is the maximum audition length? → A: 4 seconds of note plus its release (the existing pitch-preview maximum of 3840 ticks at 120 BPM).
- Q: How is the instrument chosen? → A: From the active roll track's GM program and channel. When there is no active track, it is program 0 on channel 1. The selected instrument source (MG-514) is used.
- Q: How is the lock fix scoped? → A: Changing a locked track's program is refused in the shared edit operation (`edit.locked`), so every caller is covered, and the program box is disabled on locked tracks. The channel box has the same gap; it is reported to the lead rather than changed, to keep this fix scoped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Hear a pitch by pressing a key (Priority: P1)

The musician presses a key on the keyboard strip beside the piano roll and hears that pitch through the active track's instrument (its General MIDI program, drums on the percussion channel, through the selected instrument source). Releasing the mouse button stops the sound.

**Why this priority**: It is the feature.

**Independent Test**: Press a key on the strip: the shared transport holds a one-note audition of that pitch with the active track's program and the selected instrument source, and it is playing; release: playback is stopped and the audition released.

**Acceptance Scenarios**:

1. **Given** an active piano track with program 0, **When** the key for pitch 60 is pressed, **Then** a note of pitch 60 with program 0 plays.
2. **Given** a key held, **When** the mouse is dragged to another key, **Then** the first note stops and the new pitch plays.
3. **Given** a key held, **When** the mouse button is released anywhere, **Then** playback stops.

---

### User Story 2 - No stuck notes (Priority: P1)

Whatever happens while a key is held, the sound stops: release, focus loss, the window being deactivated, the strip being hidden, Escape, another transport owner taking over, or the studio closing. A held key never sounds longer than a fixed maximum, even if every stop signal were lost.

**Independent Test**: For each stop path (release, focus out, hide, Escape, application deactivation, destruction, another owner), after the event the transport is not playing the audition, and the next audio read is silence.

---

### User Story 3 - Keyboard and assistive access (Priority: P2)

The strip is focusable with an accessible name. Up/Down move the focused key (its name, such as "C4 (60)", is announced through the accessible description), Space or Enter auditions it while held, Escape stops.

**Independent Test**: Focus the strip, press Up twice, press and release Space: the auditioned pitch is two semitones above the start key and stops on release; key auto-repeat does not restart the note.

---

### User Story 4 - Locked tracks keep their instrument (Priority: P2, MG-515 follow-up)

On a locked track, the program box in the track panel is disabled and a change is refused with the reason "the track is locked", which matches what the instrument browser and the MG-294 preview already do. Auditioning keys stays possible on a locked track because it does not change the track.

**Independent Test**: Lock a track and change its program through the track panel. The program is unchanged, no undo step is added and the reason is reported. After unlocking, the same change succeeds as one undo step.

### Edge Cases

- No track: the default program 0 (piano) is used and the status says so.
- Locked active track: auditioning is allowed (it does not change the track).
- Instrument source unavailable: the original oscillator is used, as the instrument preview selector already reports (no silent switch beyond MG-514's visible fallback).
- Pitch outside 0..127 (clicks above/below the keyboard range): ignored.
- Song playing: the audition takes the transport (the song pauses as with every other audition, MG-512); the song is not re-rendered when resumed (MG-518 cache).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Pressing a key MUST play that pitch with the active track's program and channel role through the selected instrument source, via the shared transport.
- **FR-002**: Releasing MUST stop the sound immediately and release the transport.
- **FR-003**: Focus loss, hiding, Escape, application or window deactivation, another transport owner and destruction MUST each stop the audition.
- **FR-004**: An audition MUST be finite: the rendered note lasts at most 4 seconds plus its release.
- **FR-005**: The strip MUST map y positions to pitches exactly as the roll beside it does (legacy roll rows, or an MG-407 viewport).
- **FR-006**: The strip MUST be keyboard operable and named for assistive technology; auto-repeat MUST NOT retrigger.
- **FR-007**: Auditioning MUST NOT change the song or the undo history.
- **FR-008** (MG-515 follow-up): the track panel's program spin box MUST refuse changes on locked tracks, like the instrument browser and the MG-294 preview do.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the stop paths leave the transport not playing the audition and the next read silent.
- **SC-002**: Repeated presses of the same key with unchanged instrument perform 1 render (MG-518 cache).
- **SC-003**: 0 document changes caused by auditioning.

## Assumptions

- The audition uses the existing single-owner rule (MG-512): it preempts the song like the instrument browser's pitch audition (MG-515). Mixing an audition over song playback is out of scope.
- No real speaker check is claimed; tests use logical playback.
