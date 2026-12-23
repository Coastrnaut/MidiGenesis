# Contract: non-chord classes in `studio adherence --segments` and `evaluate.adherence` `segments`

- Without the flag: unchanged.
- With it: MG-3375's keys plus the data-model additions; text line per track "TRACK: segments N, chord tones by count
  X, by time Y, flagged F".
- A track that is not judged keeps MG-3375's line and has `non_chord` and `flagged` null.
- Rules: spec FR-002, in order; previous/next note: Clarifications Q1. A resolution is judged by the chord sounding at the
  onset of the note it resolves to. A later part under the same pitch classes takes the class of the part directly before.
