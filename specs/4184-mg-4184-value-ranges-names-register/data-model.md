# Data model: MG-4184

**REGISTER number** (one per track with a REGISTER): path `/tracks/<i>/register`; what `track T REGISTER L..H moved by
semitones`; value 0; tried values -6..6 (13, whole); valid when both moved ends are within MIDI 0..127; its range is reported
in the existing `ValueRange` (from/to in semitones, tried 13).

**Settings not tried**: a fixed, sorted list of grammar keywords (see plan.md, Design). It describes the command, not the
plan.
