# Research: same seed, one control

## R1 Does the product already do this?

- **Finding**: yes. A prototype run with seed 11 gave: lead 49 to 75 notes, bass 12 to 8 notes, arpeggio average pitch 71.4 to 81.9; the
  two other tracks were identical each time. Each track draws from a random stream of its own.
- **Decision**: prove it with a test; change no product code.

## R2 Existing checks

- `cli.density_level_direction` and `cli.catalog_control_response` check one generator alone. Neither looks at the other tracks of a
  song or reads the MIDI file with an independent reader.
