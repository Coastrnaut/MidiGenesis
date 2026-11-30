# Contract: MGL corpus (MG-165)

- Location: tests/fixtures/mgl/corpus/ (`songs/`, `exercises/`, `corpus.json`).
- Every plan: MGL 1 text, canonical (`formatText` output), zero errors/warnings under `midigenesis mgl validate`, compiles with
  its manifest seed to SMF whose SHA-256 equals `midi_sha256`.
- Songs: 285..315 s; exercises: ≤ 8 bars.
- Provenance: original material written for MidiGenesis (MG-165); no copied songs, melodies, lyrics or artist imitation.
- Changing a generator or the compiler in a way that changes output requires re-recording the affected pins with the reason.
