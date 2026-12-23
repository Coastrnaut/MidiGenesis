# Quickstart: MG-4183

1. `ctest --preset agent-ninja-release -R "^(composer|core)\.setting_silences|^cli\.setting_silences"`: all pass; the
   planted modes pass with their failure lines.
2. By hand: a plan with `TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; DENSITY 0 }`;
   `midigenesis mgl validate plan.mgl` prints one note per section; `mgl compile` the same, exit 0, the MIDI unchanged.
