# Contract: `studio adherence --segments` and `evaluate.adherence` `segments`

- Without the flag: output unchanged, byte for byte.
- With it: `chord_fit.segments` (data-model) ordered by track (score order), note index, start; each track gains
  `span_chord_tone_count`. Text output adds per track: "TRACK: segments N, chord tones by count X, by time Y".
- No chord map: `segments` [] and `span_chord_tone_count` null.
- MCP: input `segments` (boolean, default false); the keys are added under `instrument`.
