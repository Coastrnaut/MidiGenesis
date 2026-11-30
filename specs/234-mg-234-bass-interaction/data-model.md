# Data model: MG-234

- **Grid**: beat = time-map beat at the span start; h = beat / 2; every onset is a multiple of h from the span start.
- **Chord at t**: context chord at t (pitch classes, root) or the key's tonic triad (root = key tonic).
- **Guide lead**: one note per beat, pitch 67..84, chord tones only (FR-003).
- **Bass note**: start, duration > 0, pitch in [low, high], velocity 1..127; notes never overlap.
- **Response rhythm**: 3-5 onsets (multiples of h, >= beat) shared by all response bars.
- **Errors**: `bass_interaction.infeasible`, `bass_interaction.unknown_strategy`.
