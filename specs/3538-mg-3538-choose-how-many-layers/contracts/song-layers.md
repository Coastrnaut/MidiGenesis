# Contract: song layers

- Brief (`mg.composer.brief/1`): `"layers": 24` (whole number 2..32), absent when not chosen. Draft (`mg.plan.draft/1`): `brief.layers`, absent when not chosen.
- Codes: `composer.brief.field` (not a whole number), `composer.brief.layers` (out of range).
- Prompt text: id `plan.layers`, version 1, value `LAYERS`. Added to the system text after two line breaks.
- Answer tokens: `planTokensForLayers(n)` = 4096 up to 8 layers, then 320 more for each.
- Plan translation row: part `layers`, brief "24", plan "20", result `changed` or `kept`.
- Advisories: `plan.layers.verse_full`, `plan.layers.low_held`, `plan.layers.names`.
- `studio song create --layers N`: result field `layers` {`chosen`, `plan_max_tokens`, `cost`}; also on a dry run (`would_send`). `studio song status --brief FILE --layers N` finds the same song.
- MCP prompt `compose_with_midigenesis`: argument `layers` ("2" to "32").
- Window: `briefLayers` (Brief tab), `aiSongLayers` (AI start step; same value), `aiSongLayersInfo` (limits and cost).
- Tuning: brief and draft field `tuning`, code `composer.brief.tuning`; prompt text `plan.tuning` version 1 (values `TUNING`, `BASS_LOW`, `GUITAR_LOW`); instruments `low_tuned_bass` (program 34, B0 to G4) and `low_tuned_guitar` (program 30, B1 to E6); song metadata `mgl.low_tuned` = "on"; window `briefTuning`.
- Variants: `orch.variant.tracks` when the tracks make more than 8 choices.
