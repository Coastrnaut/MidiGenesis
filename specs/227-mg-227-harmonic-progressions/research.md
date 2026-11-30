# Research: MG-227 Harmonic progressions

Concepts only; no progression from any specific work, no code copied. Rates and voicing choices are original.

1. **Root motion by fifths, thirds and seconds** (common-practice pedagogy, e.g. W. Piston, *Harmony*; Aldwell & Schachter, *Harmony and Voice Leading*; N. Meeùs 2000, "Toward a post-Schoenbergian grammar of tonal and pre-tonal harmonic progressions"): falling fifths and falling thirds are classed as "dominant"/strong progressions, rising fifths as weaker/retrogressive. Decision: three strategies, each a strict diatonic root-motion sequence ending on the tonic. Limitation: a diatonic cycle contains one diminished fifth (6 semitones).
2. **Pedal point** (pedagogy: a sustained bass tone under changing harmony). Decision: tonic or dominant pedal under the context chords.
3. **Modal mixture / borrowed chords** (Aldwell & Schachter; Kostka & Payne, *Tonal Harmony*): chords from the parallel mode on the same degree. Decision: parallel major/natural minor, same scale degree, probability `rate`.
4. **Applied (secondary) dominants and chains** (same sources): dominant-seventh chords resolving down a fifth. Decision: chain of `length` dominant sevenths into the tonic.
5. **Deceptive and authentic cadences** (same sources; MidiGenesis `classifyCadence` already encodes V->vi as deceptive). Decision: four-bar phrases; the existing classifier is the test oracle.
6. **Chromatic approach / planing** (jazz and popular-music arranging practice: approach chords a semitone above or below the target). Decision: half-span approach chord of the target's quality transposed by one semitone.

Alternatives considered: probabilistic progression grammars learned from corpora (rejected: corpus provenance and scope); neo-Riemannian transformations (deferred: separate feature scope).

Existing code reused: `theory::romanToChord`, `theory::classifyCadence`, MG-226 voicing optimiser. No artist or song is imitated.
