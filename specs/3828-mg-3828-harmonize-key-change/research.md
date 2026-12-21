# Research: harmonize across a key change

## Decision 1: one run per key stretch

- **Decision**: harmonize each stretch of bars with one key as a piece of its own and join the chords.
- **Rationale**: the grammars are rules between chord names (I, IV, V) of one key. A step from V of one key to I of another has no rule in them. A stretch that closes on its own final chord and opens on the new key's first chord is the plain textbook direct modulation.
- **Alternatives considered**: one search over all bars with changing vocabularies needs invented weights for steps between keys. A pivot chord search needs a rule source of its own; it can be added later.

## Decision 2: where the keys come from

- **Decision**: the song's first key and its stored key changes, by bar; the last one listed for a bar holds.
- **Rationale**: this is how the accompaniment command and the compiler already read them.
- **Alternatives considered**: estimating keys from the notes; out of scope, the song states its keys.

## Decision 3: counts over all stretches

- **Decision**: spans, strong notes and chord tones are summed; distinct chords are counted by chord symbol when there is more than one stretch.
- **Rationale**: "I" in C and "I" in Eb are two chords. With one stretch the old count by name stays.
