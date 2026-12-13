# Research: MG-3552

- **R1, the table**: names, programs and kits of `lanes.py` in the owner's song tools; the same values are in the lanes of the song text reader. The test compares both.
- **R2, playback and export are apart**: the FluidSynth path builds its events from the tracks (program, channel, controls); MIDI files all go through one function. So the mark needs one check.
- **R3, why metadata?** A new field of a track would change the saved form of every song. An entry exists only for songs that need it.
- **R4, why may program 1 be left out?** General MIDI players start with program 1, so a file without a program and a file with program 1 sound the same there.
- **R5, how is a choice recognised?** (corrected on 2026-12-13) First the numbers were compared: another number than the marked one was a choice. That lost two choices: the sound that is heard already, and
  the piano. Now each function that sets an instrument takes the mark away. The comparison stays as a second guard for code that sets the number directly.
