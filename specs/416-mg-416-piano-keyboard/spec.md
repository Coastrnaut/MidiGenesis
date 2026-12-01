# Feature Specification: MG-416 Piano keyboard

**Feature Branch**: `worktree-agent-ac7c9ba5d07f9f204` (spec directory `416-mg-416-piano-keyboard`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-416 Piano keyboard: Add 128-pitch labeled keyboard, black/white keys, scroll and audition. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Pitch labels correct; audio note-off on cancel/focus loss. Preserve existing functionality and approved Round 3 decisions."

**Context**: The layered piano roll (MG-407..MG-415) draws pitch rows but has no keyboard beside them, so a musician
cannot tell which row is which pitch or hear a pitch before writing it. This feature adds a vertical piano keyboard on
the left edge of the layered roll covering all 128 MIDI pitches, aligned row-for-row with the roll, scrolling with it,
labelled with pitch names, and playable for audition with a guaranteed note-off.

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No owner blockers identified.

- Q: What produces sound today, given the Piano key audition feature (MG-520) is not built yet? → A: A replaceable audition output (note-on, note-off, all-notes-off). This feature ships the keyboard, the note-on/off guarantee and a recording output for tests; MG-520 connects the active track's instrument. No audible output is claimed by this feature's tests.
- Q: How is "pitch labels correct" demonstrated independently of the code under test? → A: The core dumps all 128 x 3 (middle-C convention) labels and key colours; an independent reference script recomputes them from the MIDI note-number definition (octave = floor(pitch/12) + middle-C octave - 5, sharps names) and must report 0 mismatches; fixed anchors (60 C4, 0 C-1, 127 G9, 69 A4) are asserted too.
- Q: Is the middle-C convention saved? → A: No. It is a view preference held by the view for the session (default C4); durable view preferences belong to the workspace view-preference store later. Nothing is written to the song.
- Q: When are labels drawn? → A: No text below 7 px row height; from 7 px only C keys are labelled; from 12 px every key is labelled. Text never exceeds its key row, so labels cannot overlap.
- Q: How is "no stuck note" demonstrated? → A: A Qt-free randomized driver (>= 5,000 events) over the audition state machine with a recording output checks pairing and single-voice invariants; widget tests (offscreen) check Escape, focus loss and hide send the note-off through the same output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Know which pitch a row is (Priority: P1)

The musician looks at the left edge of the roll and sees a piano keyboard: one key per pitch row, white keys light and
long, black keys dark and short, octave boundaries marked. Every C carries its name (for example "C4"); when the rows
are tall enough every key carries its name. The labelling convention for middle C (MIDI 60 as C4, or C3 or C5 as some
other tools label it) is a visible setting.

**Why this priority**: Acceptance criterion: pitch labels correct.

**Independent Test**: For all 128 pitches and each middle-C convention, the label, key colour and octave boundary of
each key equal an independently computed reference; key rows line up exactly with the roll's pitch rows at several
row heights and scroll positions.

**Acceptance Scenarios**:

1. **Given** the default convention, **When** the keyboard is shown, **Then** pitch 60 is labelled "C4", 61 "C#4", 0 "C-1", 127 "G9", and 61 is a black key.
2. **Given** the convention "middle C = C3", **When** the keyboard is shown, **Then** pitch 60 is labelled "C3" and pitch 0 "C-2".
3. **Given** short rows, **When** the keyboard is shown, **Then** only the C keys are labelled (labels never overlap); with tall rows every key is labelled.
4. **Given** any vertical scroll and row height, **When** the keyboard is shown, **Then** each key occupies exactly the vertical pixels of its pitch row in the roll.

---

### User Story 2 - Hear a pitch, and never a stuck note (Priority: P1)

The musician presses a key and hears that pitch through the audition output until releasing it; sliding the pointer
across keys plays each key in turn (only one at a time). If the press is cancelled (Escape), the window loses focus,
the keyboard is hidden or the roll scrolls the key away during the press, the sounding note stops immediately.

**Why this priority**: Acceptance criterion: audio note-off on cancel/focus loss.

**Independent Test**: Driving random sequences of press, move, release, cancel, focus loss, hide and scroll events
against a recording audition output, every note-on is followed by exactly one matching note-off, at most one keyboard
note sounds at any time, and after any cancel/focus-loss/hide no note is sounding.

**Acceptance Scenarios**:

1. **Given** no note sounding, **When** the musician presses key 64, **Then** note-on 64 is sent; **When** released, **Then** note-off 64 is sent.
2. **Given** key 64 held, **When** the pointer slides to 65, **Then** note-off 64 is sent before note-on 65.
3. **Given** key 64 held, **When** Escape is pressed, the widget loses focus or is hidden, **Then** note-off 64 is sent and the later release sends nothing.
4. **Given** key 64 held, **When** the pointer leaves the key area or moves above pitch 127 / below pitch 0, **Then** note-off 64 is sent and nothing new starts.

---

### User Story 3 - Keyboard-only audition and scrolling (Priority: P2)

A keyboard user moves focus to the piano keyboard, chooses a pitch with Up/Down (Page Up/Down by octave, Home/End to
the top/bottom pitch), hears it while holding Space, and reads the focused key's name. The roll scrolls to keep the
focused key visible. The mouse wheel over the keyboard scrolls the roll vertically.

**Why this priority**: Keyboard equivalence and scroll; mouse remains the main path.

**Independent Test**: With key input only, move the focused pitch, audition it with Space press/release, and read the
accessible text "Piano key C4 (60), white key"; the roll's vertical scroll keeps the focused key fully visible.

**Acceptance Scenarios**:

1. **Given** focus on pitch 60, **When** Up is pressed, **Then** focus moves to 61 and its name is announced.
2. **Given** focus on pitch 60, **When** Space is held and released, **Then** note-on 60 then note-off 60 are sent.
3. **Given** the focused key is outside the visible rows, **When** focus moves to it, **Then** the roll scrolls so it is visible.

### Edge Cases

- Pitches outside 0..127 (scroll margins above 127 / below 0): no key drawn, no audition.
- Auto-repeated key presses while Space is held: no repeated note-on.
- A second pointer press while one key sounds (e.g. other mouse button): the first note is stopped first; never two keyboard notes at once.
- No audition output connected: the keyboard still labels and scrolls; pressing a key gives a status text "Audition unavailable" and sends nothing.
- Very small row heights (1-2 px): keys still drawn as contiguous rows; no labels; no division by zero.
- Changing the middle-C convention while a note sounds: label change only; the note keeps sounding until release.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The roll MUST show a keyboard strip with one key per MIDI pitch 0..127, aligned exactly with the roll's pitch rows for every row height and vertical scroll position the roll allows.
- **FR-002**: Keys MUST be classified white/black by pitch class (black: C#, D#, F#, G#, A#) and drawn distinguishably by more than colour alone (black keys shorter than white keys).
- **FR-003**: Pitch labels MUST use sharps and the octave number derived from the selected middle-C convention (MIDI 60 = C3, C4 (default) or C5); no labels below 7 px row height, only C keys labelled from 7 px, every key labelled from 12 px; label text stays inside its key row.
- **FR-004**: Octave boundaries (between B and C) MUST be marked.
- **FR-005**: The keyboard MUST scroll vertically together with the roll; wheel input over the keyboard MUST scroll the roll vertically.
- **FR-006**: Pressing a key MUST start audition of that pitch; releasing MUST stop it; moving to another key while pressed MUST stop the old note before starting the new one; at most one keyboard audition note may sound at a time.
- **FR-007**: Cancel (Escape), focus loss, hiding the keyboard, the pointer leaving the 0..127 key area during a press, and destroying the widget MUST each stop any sounding audition note immediately.
- **FR-008**: The keyboard MUST be keyboard operable: focusable, Up/Down one semitone, Page Up/Down one octave, Home/End to 127/0, Space (press and hold) to audition; auto-repeat MUST NOT retrigger.
- **FR-009**: The keyboard and the focused key MUST have accessible text (name "Piano keyboard"; description of the focused key "Piano key C4 (60), white key").
- **FR-010**: Audition MUST go through a replaceable audition output (the Piano key audition feature MG-520 provides the real instrument path); when none is connected, presses send nothing and say so.
- **FR-011**: Keyboard interaction MUST NOT change the song, the selection, the layer model or any saved file.

### Non-functional Requirements

- **NFR-001**: Key geometry, labels, classification and the audition note-on/off state machine MUST be Qt-free core logic testable without a display or audio device.
- **NFR-002**: Painting the keyboard MUST cost work proportional to the visible rows, not to all 128 keys or the song length.
- **NFR-003**: No network, no file writes, no provider or generation work.

### Non-goals

- Named percussion rows (MG-426 Drum lanes), playing through the active track's instrument and device output (MG-520), velocity-sensitive key presses, MIDI input from hardware keyboards, flat spellings or key-signature-aware spelling.
- Wiring the layered roll into the main window as the default editor.

### Error states

- pianoroll.audition_unavailable: no audition output connected (status text only; nothing sent).
- Out-of-range pitch (outside 0..127): ignored, never sent.

### Data ownership

- The middle-C convention, focused key and sounding note are view state; nothing is stored in the song. The audition output belongs to the playback layer.

### Key Entities

- **Key**: pitch, white/black, label text, row rectangle, octave boundary flag.
- **Keyboard layout**: viewport rows, label policy, middle-C convention.
- **Audition state**: currently sounding pitch (or none), its source (pointer or key), output connection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For all 128 pitches x 3 middle-C conventions, 100% of labels and black/white classifications equal an independently computed reference.
- **SC-002**: Over at least 5,000 random input events (press, move, release, cancel, focus loss, hide, scroll), 100% of note-ons are matched by exactly one note-off, never more than one note sounds, and 0 notes sound after any cancel, focus loss or hide.
- **SC-003**: Key rows match roll rows exactly at row heights 1..64 and 20 or more scroll positions each (0 pixel mismatches).
- **SC-004**: The full journey (focus keyboard, choose pitch, audition, release) completes with keyboard input only.

## Assumptions

- Default convention MIDI 60 = "C4" (scientific pitch notation, matching existing pitch names in the roll and exports); C3 and C5 are offered because DAWs differ.
- Fixed audition velocity 100 (reversible default; velocity-sensitive press is a non-goal).
- The audition output is a seam until MG-520 connects the active track's instrument through the transport service.
- Research sources come from S560..S569 (MIDI pitch numbering and naming, keyboard/listbox accessibility, DAW piano-roll keyboard conventions).
