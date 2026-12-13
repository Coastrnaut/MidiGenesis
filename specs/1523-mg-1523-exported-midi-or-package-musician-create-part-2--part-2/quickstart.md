# Quickstart: A single-track MIDI file for hardware

1. `midigenesis export song.mgproj --dir out --no-audio --format-0`.
2. `mg_oracle_smf --tuples` on both MIDI files: the same notes by channel, start, length and velocity.

The tests are written and not run in this build phase.
