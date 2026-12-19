# Research: MG-1524

- Decision: sixteenth grid (`L:1/16`). Rationale: integer lengths in ABC and power-of-two (dotted) values in LilyPond; MusicXML stays
  the exact score. Alternative: per-song finest grid (tuplets) — much larger writer, not needed for the AC.
- Decision: voices by greedy assignment per part (notes sorted by start, then higher pitch first; first voice whose last end <= start).
  Rationale: no note is shortened (MG-1521's rule holds in notation too). Alternative: chords with the shortest length (loses lengths).
- Decision: explicit accidental on every ABC note. Rationale: ABC accidentals carry through the bar and the key; explicit marks make
  each note stand alone, which the product reader and others accept.
- Decision: LilyPond absolute pitch mode (`c'` = middle C) and `\version "2.24.0"`. Rationale: no relative-octave state to get wrong.
- Decision: LilyPond check. LilyPond is not installed here (`where lilypond` finds nothing); the test runs it when the configure step
  finds it, else a structural check (balanced `{}` and `<< >>`, each bar's durations sum to the bar length, valid tokens). The test
  prints `lilypond: engraved` or `lilypond: not installed, structural check only`.
- Decision: refusals `notation.empty` (no pitched notes) and `notation.meter` (bar not a whole number of sixteenths), checked before
  the bundle writes anything.
