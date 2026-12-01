# Research: MG-416 Piano keyboard

Full notes: docs/round3/research/piano-keyboard.md. Sources: S560 (new), S561 (new), S151, S300 (existing).

## Decision 1: Pitch numbering and middle-C convention

- Decision: MIDI 60 is middle C; default label "C4" (pitch 0 = "C-1", 127 = "G9"), with selectable "C3" (Ableton
  shows its note ruler as C-2..C8, S560) and "C5" conventions. Sharps only.
- Rationale: the note number is fixed by MIDI (S151 note on/off carry a 0..127 key number); the octave label differs
  between products, so it must be a visible, switchable view preference. C4 matches existing names in the roll
  (`pitchName`) and exports (`keyName(p, 4)`).
- Alternatives: fixed C3 (confuses users of scientific pitch notation); flats/key-aware spelling (non-goal).

## Decision 2: Audition through a replaceable output with a guaranteed note-off

- Decision: a single-voice state machine sends note-on on press, note-off before any new note, on release, cancel,
  focus loss, hide, leaving the key range and destruction. Auto-repeated key presses are ignored (Qt reports them via
  `QKeyEvent::isAutoRepeat`, S561).
- Rationale: DAW keyboards preview the clicked pitch (S560, 10.4.2 Previewing Notes); a missing note-off leaves a
  stuck note (S151 note-off semantics).
- Alternatives: all-notes-off only (silences unrelated audition sources); render a clip through the transport (would
  preempt song playback; MG-520 decides the real path).

## Decision 3: Geometry shared with the roll

- Decision: keys use exactly `Viewport::yOfPitch` and `rowHeight`; the keyboard owns no scroll state.
- Rationale: one source of truth for the vertical mapping; no drift between keyboard and roll (S300 QWidget focus and
  accessible-name properties used for the widget).
