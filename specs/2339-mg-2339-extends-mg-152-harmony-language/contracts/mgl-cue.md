# Contract: MGL CUE statement

Text: `CUE 42.5 SECONDS` (once, before the first SECTION). JSON: `"cue_seconds": 42.5`. Format: after the TEMPO lines.
Diagnostics: `mgl.sem.range` (/cue_seconds: 0 < x <= 3600, <= 3 decimals), `mgl.cue.unreachable` (/cue_seconds,
stage value, error: "the cue needs <T> BPM from bar <b> (more than 15% from <T0> BPM); <n> bars in '<section>' would fit", or "no bar count of '<section>' would fit").
Inspect: see data-model.md. Plans without CUE: all outputs byte-identical.
