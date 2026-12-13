# Data model: MG-1518

Nothing new is stored. `harmonies[].voicing` (close, open, drop2, drop3, spread) keeps its name and values.

- Chord: the notes of one track that start at the same tick and have three or more different pitch classes.
- Voice: the highest note of one pitch class in the chord.

- Song metadata `mgl.voicing`: `heard` when a chord of the song follows VOICING; absent otherwise. Written by the compiler only.
