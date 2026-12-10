# Data model: MG-1067 (additions to SongFromSourceRequest)

- `targetMeter`: optional (numerator, denominator); refused when different from the source meter.
- `additiveGroups`: optional positive groups for x/8 drums (default by numerator 5, 7, 9).
- `pickupTicks`: 0..one source bar; `pickupPolicy`: "repeat" (default) | "into_next".
- `cancel`: optional jobs::CancelToken; `deadlineMs` (0 = none) with `clockMs` (default steady clock);
  `maxNotes` (default 200000).
