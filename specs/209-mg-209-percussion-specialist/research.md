# Research: MG-209 Percussion specialist

## Decision 1: GM mapping and channel

- **Decision**: General MIDI percussion is on channel 10. Keys 35..81 are the GM1 percussion set, using the
  project's existing `gm::` constants and the MG-233 kit map.
- **Rationale**: S086 is the official GM page. Its register entry records the limitation that the percussion
  table was not verified from the page itself. The specialist checks the range and channel only and makes no
  claim beyond that.
- **Alternatives**: GM2 extended keys (out of scope; not verified).

## Decision 2: timing

- **Decision**: a hit counts as on the grid when it lies within PPQ/24 of the sixteenth or sixteenth-triplet grid.
- **Rationale**: grid onsets are the basis of rhythm description (S021). A small tolerance admits gentle
  humanization while rejecting misplaced hits. Microtiming is discussed in S020 as a motivation; no perceptual
  claim is made.

## Decision 3: playability

- **Decision**: at most 2 hands and 2 feet per instant (feet: 35, 36, 44), and no open and closed hi-hat
  together.
- **Rationale**: this is a simple, original limb model of a seated drum-kit player. It is a rule of thumb, not a
  performance study.

## Decision 4: genre sensitivity and density control

- **Decision**: the genre profile's drum strategy goes first, followed by the other catalog drum strategies. A
  hits-per-bar range acts as a filter, and a requested fill must appear in the last bar.
- **Rationale**: the genre profiles (MG-250) already document drum engines per genre without naming artists.
  Filtering measured density keeps the control exact and verifiable, unlike engine parameters that only
  influence density indirectly.

## Sources

S086 (with its limitation), S021, S020 (register). No recordings, named patterns or artist styles.
