# Contract: song layers

- Brief (`mg.composer.brief/1`): `"layers": 24` (whole number 2..32), absent when not chosen. Draft (`mg.plan.draft/1`): `brief.layers`, absent when not chosen.
- Codes: `composer.brief.field` (not a whole number), `composer.brief.layers` (out of range).
- Prompt text: id `plan.layers`, version 1, value `LAYERS`. Added to the system text after two line breaks.
- Prompt text `plan.channels`, version 1 (MG-3546): added after `plan.layers` for more than 15 layers; it asks for the line `CHANNELS REPEAT` when more than 15 tracks are melodic.
- Answer tokens: `planTokensForLayers(n)` = 4096 up to 8 layers, then 320 more for each.
- Plan translation row: part `layers`, brief "24", plan "20", result `changed` or `kept`.
- Advisories: `plan.layers.verse_full`, `plan.layers.low_held`, `plan.layers.names`.
- `studio song create --layers N`: result field `layers` {`chosen`, `plan_max_tokens`, `cost`}; also on a dry run (`would_send`). `studio song status --brief FILE --layers N` finds the same song.
- MCP prompt `compose_with_midigenesis`: argument `layers` ("2" to "32").
- Window: `briefLayers` (Brief tab), `aiSongLayers` (AI start step; same value), `aiSongLayersInfo` (limits and cost).
- Tuning: brief and draft field `tuning`, code `composer.brief.tuning`; prompt text `plan.tuning` version 1 (values `TUNING`, `BASS`, `GUITAR`, `BASS_LOW`, `GUITAR_LOW`); instruments `<tuning>_bass` (program 34, up to G4) and `<tuning>_guitar` (program 30, up to E6), from the lowest string of the tuning: D1 and D2, C#1 and C#2, C1 and C2; song metadata `mgl.low_tuned` = id of the tuning, the lowest one when a plan names several; window `briefTuning`.
- Variants: `orch.variant.tracks` when the tracks make more than 8 choices.
