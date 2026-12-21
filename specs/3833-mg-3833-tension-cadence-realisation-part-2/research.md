# Research: measuring what a direction changes

## Decision 1: leave one direction out and compare

- **Decision**: the effect of a direction is the difference between the song and the song of the same plan without it, with the same seed.
- **Rationale**: it needs no list of known failures, so it also finds inert directions that no rule foresaw. Random streams are keyed by track and section names, so leaving a direction out moves no other draw.
- **Alternatives considered**: more static rules like MG-637 and MG-1401; they only find what somebody thought of. Leaving out all directions at once hides which one acts.
- **Limit**: two directions that each hide the other (for example the same DENSITY on track and section block) both look inert alone. The report says "without it the notes are the same", which is true.

## Decision 2: energy from loudness

- **Decision**: the energy at an onset is read back from the ratio of the velocity to the one without ENERGY (factor (0.6 + 0.4 e) / 0.8, docs/mgl/grammar.md), on notes with the same start and pitch in both songs, mean over the onset; notes at 1 or 127 are left out.
- **Rationale**: it is the inverse of the documented rule. A drum engine that also reads the energy may play other hits, therefore only common notes count.

## Decision 3: the chord that sounds

- **Decision**: reuse the chord guess of the import estimate (MG-1602) on the notes of the pitched tracks inside the chord's span.
- **Rationale**: one method for "which chord is this". It never sees the plan's chords, so it cannot repeat them.
- **Alternatives considered**: comparing with the planned chord tones only; that cannot name another chord.

## Decision 4: tension apart from energy

- **Decision**: sound rules 3: in a section with an ENERGY, TENSION changes pitches, density and register but no velocity.
- **Rationale**: since MG-637 TENSION also scales velocity by up to 15%, so ENERGY and TENSION cannot be set apart. Without an ENERGY nothing states the loudness, and TENSION keeps shaping it.
- **Alternatives considered**: changing the default (moves stored and seeded songs); a new word in the plan language (a larger change for the same result).
