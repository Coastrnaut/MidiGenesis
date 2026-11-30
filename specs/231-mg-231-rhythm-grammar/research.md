# Research: MG-231 Rhythm grammar

Concepts only; no named groove template, commercial pattern, recording or corpus is used. All patterns are
generated from the definitions below or are original fixed variants chosen for testability.

## Sources

- **S019** Longuet-Higgins & Lee (1984), *The Rhythmic Interpretation of Monophonic Music* (bibliographic record;
  content as summarised by later literature): metrical hierarchy and syncopation relative to a declared metre.
  Used for: placing accents relative to metric positions (downbeat / beat / off-beat). Limitation: duple-oriented,
  monophonic.
- **S021** Toussaint (2005), *The Euclidean Algorithm Generates Traditional Musical Rhythms* (abstract): onsets on a
  pulse grid, even distribution, rotation as a distinct pattern. Used for: pulse-grid representation and rotation
  (displacement). Limitation: evenness is not stylistic fit.
- General theory concepts (no specific text relied on): additive rhythm (groups of 2 and 3 pulses), metric
  displacement (a figure shifted against the metre; term used by H. Krebs), hemiola (three equal values across two
  triple bars), cross-rhythm (a recurring pulse that does not divide the bar), hocket (a line divided between voices),
  complementary rhythm (interlocking layers), density alternation.

## Decisions

1. Exact integer ticks on a half-beat pulse grid; the hemiola uses thirds of two bars, which are whole ticks for the
   supported metres (two bars of 4/4 = 3840 ticks, 3/4 = 2880, 6/8 = 2880).
2. Accents carried in velocity (three levels) and layers in register halves, so properties can be read from MIDI notes.
3. A `variant` parameter (0 seeded, 1/2 fixed) makes exact fixtures possible without golden-master hashes.
4. Seeded choices are redrawn a bounded number of times and fall back to variant 1, never to a rule-breaking result.

Alternatives: extending `additive_meter_riff` or `polyrhythm_layers` (rejected: their fingerprints are frozen); tuplet
grids beyond the hemiola (non-goal).

## Provenance and licence

Original implementation, MIT; no code or data consulted or copied.
