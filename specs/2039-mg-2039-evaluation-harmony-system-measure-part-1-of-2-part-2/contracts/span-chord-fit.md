# Contract: span chord fit (MG-2039)

Library: `std::vector<SpanChordFit> spanChordFitByTrack(const Composition&, const HarmonicSettings&)`
(include/midigenesis/analysis/chord_fit_span.h).

Instrument `chord_fit` block (midigenesis.adherence_instrument/1, additive fields):

- per track: `span_chord_tone_time` (number rounded to 6 decimals, or null when no covered time or no chord map),
  `uncovered_ticks` (integer, or null with no chord map). Existing fields unchanged.
- block: `span_pass_line`: null; `span_note`: "span_chord_tone_time follows each note through every chord sounding under
  it (time-weighted); no pass line until research calibrates one. chord_tone_time judges the whole note by the chord at
  its onset (the frozen E29 reading, 0.5 line)".

Test: `evaluation.chord_fit_span`.
