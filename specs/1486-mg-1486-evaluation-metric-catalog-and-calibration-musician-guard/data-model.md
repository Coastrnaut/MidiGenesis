# Data model: MG-1486

- **PlayabilityKind**: `Polyphony` | `HandSpan`.
- **PlayabilityFinding**: kind; part (track name); tick; bar (1-based); beat (1-based); pitch; pitchName; measured
  (notes sounding, or hands needed); limit (maxPolyphony, or hands); span (hand span in semitones, HandSpan only, else 0);
  instrument (name). Ordered by tick, then part order, then pitch.
- **PlayabilityPart**: part; instrument; source ("program" | "role default" | "tuning"); handSpanChecked;
  polyphonyFindings; handSpanFindings.
- **PlayabilityReport**: findings; parts (pitched parts in track order); polyphonyFindings; handSpanFindings (totals).
- **HandSpan entry**: instrument name; hands; semitones per hand. Table: acoustic_piano 2/14, electric_piano 2/14.
