# Research: MG-3654

## R1 Built-in texts
- **Decision**: The six sheets hold short texts written for the product from the chart reader's own rules: lanes, PAT/SECTION, the CHART 2 CHORDS line, and CHART 3 swing and ramps. Each sheet's system text is a few sentences:
  - reply with one chart only;
  - use only the listed lanes;
  - keep every brief field.
- **Rationale**: Owner Q4 (whether harness or PM sheets ship) is open, and CLAUDE.md forbids copying private content. A person can still use any guide by supplying a sheet file.
- **Alternatives**: Ship the harness guides. Rejected until Q4 is answered.

## R2 Lane table source
- **Decision**: `chart::dialectInfo(dialect).lanes`, in track order, written as `NN CODE name`. NN comes from the track name's own number.
- **Rationale**: The reader is the one authority on lanes, so the table never drifts from it.

## R3 Scale speller
- **Decision**: Reuse the MG-3653 speller (one letter per step, single accidentals), made public as `spelledScaleOf(tonic, mode)`.
- **Rationale**: The brief and the prompt must agree on note names (parity row 25).

## R4 Metre rule
- **Decision**:
  - steps = num × 16 / den;
  - simple metres count quarter beats of 4 steps;
  - compound metres (6/8, 9/8, 12/8) count dotted beats of 6 steps, and the written chart tempo = round(felt × 1.5);
  - 5/4 is grouped 3+2 beats and 7/8 is grouped 2+2+3 eighths;
  - additive `a/b+c/d` lists each part;
  - the example line numbers the beats over one bar of dots.
- **Rationale**: Parity row 27.

## R5 Tuning line
- **Decision**: Industrial: the lowest guitar string is the tonic at the highest octave whose pitch is at or below E2 (MIDI 40). Funk: standard tuning, with E2 as the lowest string.
- **Rationale**: Parity row 32. The product has no tuning field in the brief, so the line is derived from the tonic, which is deterministic.

## R6 Hashes
- **Decision**: sha256 over the exact UTF-8 bytes of each part. The sheet hash is the canonical JSON without `sha256`. The manifest hash is the canonical JSON without its own `sha256`.
