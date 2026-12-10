# Data model: MG-1067 (additions to SongFromSourceRequest)

- `targetMeter`: optional (numerator, denominator); refused when different from the source meter.
- `additiveGroups`: optional positive groups for x/8 drums, summing to the numerator (else `song_from_source.bad_groups`,
  also for a non-x/8 source); default by numerator 5: 2+3, 7: 2+2+3, 9: 2+2+2+3, none otherwise (role engine + note).
- `pickupTicks`: 0..one source bar; `pickupPolicy`: "repeat" (default) | "into_next"; anything else `bad_pickup`.
- `cancel`: optional jobs::CancelToken; `deadlineMs` (0 = none) with `clockMs` (default steady clock);
  `maxNotes` (default 200000).
