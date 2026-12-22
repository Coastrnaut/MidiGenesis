# Research: MG-2421

- **Decision**: carry declarations as song marks (`mg:declare`), opt-in with `--song-marks`.
  **Rationale**: MG-1527/1532 already define the opt-in, lossless channel for song data in MIDI; reuse keeps plain exports
  byte-identical. **Alternatives**: a sidecar file (rejected: song.mid alone must carry it); always-on meta events (rejected:
  changes every export and golden).
- **Decision**: only three names (tensions, swing, style), mapped to metadata `analysis.tensions|swing|style`.
  **Rationale**: these are the declarations the metrics read (metric_harmonic.cpp, metric_rhythm.cpp, metric_style.cpp).
  **Alternatives**: all metadata (rejected: would leak arbitrary text such as provenance into files).
- **Decision**: values limited to 64 characters, no control characters; first occurrence wins; others warn
  `import.declaration_text_ignored`. **Rationale**: matches the chord-mark limits (kMaxName 64).
- **Decision**: the MG-288 power-riff verdict depends on the style passed to interpretMetric, not on metadata; the test checks
  it stays PASS after the round trip and checks the declared style text separately.
