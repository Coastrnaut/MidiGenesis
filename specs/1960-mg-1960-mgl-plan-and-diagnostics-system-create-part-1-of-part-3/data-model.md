# Data model: MG-1960

- Calibrated band (existing, MG-635): metricId, low, high, basis.
- Chord-tone-fit note: severity note; code `mgl.compile.chord_tone_fit`; path `/genre`; location the GENRE token;
  message per contracts/chord-tone-fit.md; no hint.
- Alarm rule: fires iff GENRE is set, its profile has a `harmony.chord_tone_ratio` band with high < 1.00, the compile
  succeeded, the metric is known, and value > high (strict).
