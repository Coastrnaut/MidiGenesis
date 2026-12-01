# Research notes: MG-416 Piano keyboard

Sources: S560, S561 (new); S151 (Summary of MIDI 1.0 Messages) and S300 (QWidget accessible name/description) are
existing register entries used as background. Paraphrased; design inputs only.

| Source | What it says (paraphrase) | Design hypothesis | Alternatives considered | Test |
|---|---|---|---|---|
| S560 Ableton Live 12 manual, 10.1 and 10.4.2 | The note ruler is labelled by octave (C-2..C8) and includes a piano keyboard; with Preview on, clicking a key plays the pitch | Keyboard aligned with pitch rows, octave labels, playable preview; middle-C convention visible and switchable because products differ | Pitch numbers only; one fixed convention; no preview | `core.pianoroll_keyboard`, `core.pianoroll_keyboard_oracle`, `test_layered_roll_keyboard` |
| S561 Qt QKeyEvent::isAutoRepeat | Key events go to the focused widget; auto-repeat is flagged on the event | Ignore auto-repeat so a held Space gives one note-on and one note-off | Retrigger on repeat; timer debouncing | `test_layered_roll_keyboard` auto-repeat case |
| S151 MIDI 1.0 message summary (existing) | Note on/off carry a 0..127 key number | Key number is the identity; label is presentation only; every note-on needs a note-off | All-notes-off as the only stop | Randomized audition driver |

Design notes (project decisions):

- Default label convention MIDI 60 = C4 (scientific pitch notation), matching the roll's existing `pitchName` and the
  export `keyName(p, 4)`; C3 and C5 are offered because DAWs and hardware differ (the octave name of note 60 is not
  fixed by MIDI; S560 shows a C3-based ruler).
- Labels: none below 7 px rows, C keys only from 7 px, all keys from 12 px; text is clipped to its row.
- Audition output is a seam (`AuditionOutput`); MG-520 (Piano key audition) connects the active track's instrument.

## Limits

- No audible output was produced or heard; tests use a recording output. No screen-reader session was run.
