# Data model: harmonicity dial

- **ParamSpec harmonicity** on `chord_tone_weighted`: min 1, max 16, default 4, opt-in, integer false.
- Effect: weight of a scale pitch that is a tone of the chord sounding at the step = harmonicity; other scale pitches 1;
  both divided by (1 + |pitch − previous| / 2).
