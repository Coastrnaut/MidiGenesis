# Data model: MG-4151
- AnswerRequest: track, startBar < endBar (0-based, end not included), atBar (not inside the source bars), mode real or
  diatonic, semitones or steps, allowOctave.
- AnswerProposal: the scoped proposal (base token, result song, scope = the part over the answer bars), the relation
  report, its text, the number of answer notes.
- Refusals: `motif.empty` (no note of the part starts in the source bars), `motif.locked` (lock over the answer bars or a
  locked part), `motif.invalid` (bad bars, overlap, unknown part), and the library's `motif.range`.
