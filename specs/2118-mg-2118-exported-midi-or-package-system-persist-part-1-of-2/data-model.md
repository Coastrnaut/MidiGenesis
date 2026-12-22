# Data Model: MG-2118

- SmfTuningGap.keyTuned: bool, default false; true when the notes were kept by key tuning.
- SmfTuningGap.sameKeyOverlaps: int, default 0; notes left on today's route because a same-key overlap needed a second tuning.
- Export report item `tuning_gap`: target, track, detail "<n> notes tuned by key, not by bend" (disposition changed) or "the
  tuning record cannot be read" (dropped).
- Score marks: wedge (crescendo, diminuendo, stop), pedal (start, stop), words (rit., accel.), each at a measure and offset.
