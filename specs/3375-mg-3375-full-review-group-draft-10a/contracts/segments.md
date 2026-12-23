# Contract: `studio adherence --segments` and `evaluate.adherence` `segments`

- Without the flag: output unchanged, byte for byte.
- With it: `chord_fit.segments` (data-model) ordered by track (score order), note index, start; each track gains
  `span_chord_tone_count` and `track_index`.
- Text output with it: "outcome pass" or "outcome fail: FIELD, FIELD", then per track "TRACK: segments N, chord tones by
  count X, by time Y"; "TRACK: segments N, not judged (no chord sounds under it)" when no segment is covered;
  "TRACK: segments 0, not judged (no chord map)" without a chord map. The same text stands in `result.text`.
- No chord map: `segments` [] and `span_chord_tone_count` null.
- MCP: input `segments` (boolean, default false); the keys are added under `instrument`, without `text`. `segments` true
  without `plan`: refused with `mcp.evaluate.brief`.
