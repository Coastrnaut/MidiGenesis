# Contract: `studio melody expectancy`

`midigenesis_ws studio melody expectancy (--input FILE | --project DIR) [--track N] [--json]`
(also `midigenesis_studio_core studio ...`).

- Parameters (closed schema): `branch` (with --project), `track` (string of a whole number >= 0). Any other parameter is
  refused `studio.usage.params`, exit 2, before the song is read.
- Result: `{schema: "mg.studio.melody_expectancy/1", track, track_name, model_inputs: ["pitch_before_previous",
  "previous_pitch", "pitch"], melody_notes, scored, notes: [{index, tick, position, id, pitch, inputs: {pitch_before_previous,
  previous_pitch, pitch}, parts: {proximity, registral_direction, intervallic_difference, registral_return}, total}],
  outcome: "explained" | "too_short", note}`.
- Errors: no pitched track or `--track` not a pitched track: `studio.usage.track`, exit 2.
- Read-only, offline; numbers rounded once to 6 decimals.
