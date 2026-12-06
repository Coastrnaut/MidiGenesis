# Generator pipelines (MG-254)

A generator pipeline chains catalog strategies and transformations declaratively: generate a melody with one
strategy, develop it with motif transforms, let a bass follow it on chord tones, take the rhythm of a drum pattern
with the pitches of a melody, and write the results into a composition. Pipelines are data (JSON); no code is
loaded. Everything runs offline and is deterministic for a given document and seed.

API: `midigenesis/generators/pipeline.h` (Qt-free `mg_core`). CLI: `midigenesis pipeline`.

## Document

```json
{
  "schema": "midigenesis.pipeline", "version": 1, "seed": 7, "startBar": 0, "bars": 8,
  "stages": [
    {"id": "lead", "op": "generate", "strategy": "contour_arch", "role": "lead", "low": 60, "high": 84},
    {"id": "lead_dev", "op": "transform", "input": "lead",
     "transforms": [{"name": "invert", "axis": 72}, {"name": "retrograde"}, {"name": "humanize", "amount": 0.3}]},
    {"id": "bass", "op": "follow", "input": "lead", "role": "bass", "low": 28, "high": 55, "every": 2},
    {"id": "drums", "op": "generate", "strategy": "drums_rock", "role": "drums"}
  ],
  "outputs": [{"layer": "lead_dev", "role": "lead"}, {"layer": "bass", "role": "bass"}, {"layer": "drums", "role": "drums"}]
}
```

Full examples: `tests/fixtures/pipeline/melody_bass.json`, `tests/fixtures/pipeline/rhythm_pitch.json`.

Each stage defines one layer named by its `id` (`[a-z0-9_]{1,32}`) and may reference only layers of earlier stages.

| Operation | Inputs | Result |
|---|---|---|
| `generate` | none; `strategy`, optional `role` (default: the strategy's first role), `low`/`high` (default: the catalog fixture range of the role), `params` | the strategy's notes over the region |
| `transform` | `input`, `transforms` (0..8, applied in the listed order) | the transformed layer |
| `follow` | pitched `input`; `role` (default bass), `low`/`high` (default 28..55), `every` beats (1..8, default 1) | per grid cell the first source onset; the note lasts until the next selected onset, at the highest chord tone below the source pitch in range (tonic triad when there is no harmony) |
| `rhythm_pitch` | `rhythm` layer, pitched `pitch` layer | timing and velocity of the rhythm layer with the pitch sequence of the pitch layer cycled |
| `merge` | `inputs` (1..8 layers of one type) | union of the layers |

## Transforms

| Family | Transform | Arguments | Layer types |
|---|---|---|---|
| motif | `transpose` | `semitones` -48..48 | pitched |
| motif | `transpose_degrees` | `steps` -21..21 (key scale) | pitched |
| motif | `invert` | `axis` 0..127 (p -> 2 axis - p) | pitched |
| motif | `retrograde` | - (note [s, e) -> [S + E - e, S + E - s) in the region [S, E)) | both |
| motif | `augment` / `diminish` | `factor` 2..4 (relative to the region start; diminish uses integer division) | both |
| motif | `sequence` | `interval` -24..24, `repetitions` 1..16 (copy k shifted by k region spans) | pitched |
| harmony | `snap_chord` | - (nearest chord tone, ties downward) | pitched |
| rhythm | `quantize` | `grid` 10..1920 ticks | both |
| rhythm | `groove` | `template` (groove template name), `amount` 0..1 | both |
| expression | `velocity` | `scale` 0..4 (default 1), `offset` -127..127 (default 0) | both |
| expression | `humanize` | `amount` 0..1 (seeded) | both |
| expression | `articulation` | `value` normal, staccato, legato, accent, tenuto, marcato | both |
| arrangement | `double_octave` | `octaves` -3..3, not 0 | pitched |
| arrangement | `clamp_range` | `low`, `high` (high - low >= 11), octave folding | pitched |

Pitch-changing transforms never clamp silently: a pitch outside 0..127 is the error `pipeline.pitch_out_of_range`
(use `clamp_range` to fold). Exact identities hold and are tested: retrograde twice, invert twice about one axis,
transpose by +n then -n, augment(k) then diminish(k), velocity(1, 0), quantize of aligned notes, an empty transform
list. Order matters and is preserved (for example `transpose +12` then `clamp_range` differs from the reverse).

## Types, determinism and provenance

- Layers are **pitched** or **percussion** (generated for the drums or percussion role); the type is propagated and
  checked statically for every operation and output before anything runs.
- Every random draw uses a stream derived from the seed and the stage id (`pipeline:<id>`; the registry then
  substreams by strategy id), so inserting an unrelated stage never changes other layers.
- The result lists for every stage: operation, strategy id and version, resolved parameters, stream name, inputs,
  notes in/out, skipped follow onsets, a SHA-256 fingerprint of the layer and a description of the transform chain.
  The pipeline fingerprint is the SHA-256 of `"<stage>:<fingerprint>;"` concatenated in stage order. Fingerprints
  identify note data; they say nothing about musical quality.

## Writing into a composition

`applyPipeline` binds each output to a track (explicit `track` id, else the first track with the role, else a new
track) and works on a copy that is committed only when every output succeeded. Locked tracks are refused
(`pipeline.locked_track`); locked notes and every event with an onset outside the region stay byte-identical; layer
notes outside the region are dropped and durations clipped at the region end; chords, sections, tempo and other
tracks are never touched. Two outputs may not target the same track.

## Bounds and errors

At most 32 stages, 16 outputs, 64 bars (start bar 0..1023), 4096 notes per layer (checked after every operation),
8 transforms per stage, 8 merge inputs and 16 sequence repetitions. Error codes: `pipeline.bad_json`, `bad_schema`,
`bad_version`, `empty`, `too_many_stages`, `too_many_outputs`, `bad_region`, `bad_id`, `duplicate_layer`,
`unknown_layer`, `unknown_op`, `unknown_transform`, `too_many_transforms`, `bad_param`, `unknown_strategy`,
`disabled_strategy`, `role_mismatch`, `type_mismatch`, `pitch_out_of_range`, `time_out_of_range`, `too_many_notes`,
`stage_failed`, `locked_track`, `unknown_track`, `duplicate_target`. Messages name the stage.

## CLI

```
midigenesis pipeline PIPELINE.json [--seed N] [--project FILE.mgproj] [--out FILE.mid] [--json]
```

Without `--project` the catalog fixture context is used (D minor, 128 BPM, 4/4, i-VI-III-VII) and outputs become new
tracks; with `--project` outputs are applied to that project's tracks (the project file is not modified). `--out`
writes the resulting composition as MIDI; `--json` prints the provenance. Exit codes: 4 parse, 5 validation, 6
run/apply failure.

## Sources

Design lineage only (register): S044 (functional taxonomy of generation systems: melody, harmony, rhythm and
arrangement functions), S043 (survey of algorithmic composition methods, including hybrid systems). Motif transforms
are textbook technique (see MG-223). Original implementation; no copied code or music.
