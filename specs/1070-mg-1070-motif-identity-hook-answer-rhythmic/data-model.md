# Data model: MG-1070

- **SourceSelection**: track (StableId), begin, end (ticks, begin < end), optional pitch range (low, high), voice
  (`highest` default, `lowest`, `range`).
- **NoteFigure**: figure (MG-223 Figure, degree = index), pitches (int per note), scaleDegrees (int per note, key at
  onset), chromatic (bool per note), begin (tick), track.
- **AnswerSpec**: targetBegin, mode (`real` | `diatonic`), semitones or steps, allowOctave, low, high.
- **RhythmRelation**: kind (`displacement` offset | `dotted` | `augment` p,q | `diminish` p,q | `rotate` k).
- **EndingSpec**: beats (default 2), landing degree (1..7) or `open`, hard (default true when a degree is given).
- **RelationPair**: source (onset, duration, pitch), result (onset, duration, pitch), interval, timeOffset, holds,
  note (`chromatic_source` when applicable).
- **RelationReport**: relation text, pairs, holds (all pairs hold), octaveShift (int), landing (optional Finding).
- **Errors**: motif.invalid, motif.range, motif.overrun, motif.locked, motif.contour.
