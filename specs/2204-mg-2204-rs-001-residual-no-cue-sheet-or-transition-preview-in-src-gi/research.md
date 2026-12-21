# Research: Album transition preview and cue sheet (MG-2204)

- Decision: song length is the latest note end through the tempo map. Rationale: the same rule as the listening excerpt (MG-1140); a
  section end or trailing event is not heard. Alternative: `Composition::endTick()` (includes section ends), rejected for that reason.
- Decision: the cue sheet is JSON plus CSV, not a `.cue` audio cue file. Rationale: a `.cue` file names an audio file and frames of 1/75 s;
  the album has no master audio. CSV opens in a spreadsheet and a DAW marker import. Alternative: `.cue`, can be added later.
- Decision: the transition is placed by seconds on a new tempo map that carries each part's tempo changes. Rationale: the songs may have
  different tempos and ppq; seconds are what is heard, and carrying the tempos keeps the bar grid of each part. Alternative: one fixed
  tempo, rejected because the grid in a DAW would not match the songs.
- Decision: channel rules keep a part's sound when the two songs share a channel. Rationale: the SMF writer sends each track's program at
  tick 0, so two programs on one channel would make the second part play with the wrong sound.
- Decision: millisecond rounding per song, start as a sum of rounded values. Rationale: the written start of every song then equals the
  written sums exactly (SC-001).
- Decision: CLI only. Rationale: the studio command line is the workspace interface; a window can follow under its own id.
