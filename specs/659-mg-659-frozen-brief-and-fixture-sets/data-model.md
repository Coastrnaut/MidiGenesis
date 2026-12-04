# Data model: Frozen brief and fixture sets

## Brief (`main/briefs/main-NN.md`, NN = 01..24)
- Line 1: provenance HTML comment (`<!-- provenance: ... -->`); the prose is every following line.
- Genre = genre table index (NN-1) // 3; level = (NN-1) % 3 + 1.
- Rule: states exactly the targets of its level (FR-003); no shared 6+ word sentence with another brief.

## Target sidecar (`main/sidecars/main-NN.targets.json`)
- Valid against tests/fixtures/r6/brief-targets.schema.json (schema `midigenesis.r6.brief_targets.v1`).
- `brief_id` = `main-NN`; `hints.genre` = genre name.
- Values equal the seeded draw; `stated_in_text` follows the level; section bars sum to `length_bars`.

## Song (`main/songs/main-NN.mgl`)
- MGL 1 text; leading `//` provenance lines naming author, model id, date, MG-659 and `main-NN`.
- KEY = sidecar key as `TONIC_MODE`; first TEMPO = tempo; first METER = metre; SECTION lines = sidecar sections
  (name upper-cased, spaces to `_`), same order and bars.

## Planted-transform seed list (`main/planted-transform-seeds.json`)
- `schema` `midigenesis.r6.planted_transform_seeds.v1`, `family` 20261203, `rule`, `transforms` (7), `entries`
  (168 objects: `song`, `transform`, `seed`).

## Fixture manifest (`manifest.json`)
- See contracts/fixture-manifest.md.

## Registered-run record (written by later features)
- Any JSON under docs/lab/engineering/rounds/round6/results/ with top-level `fixture_set_sha256` or
  `fixture_manifest_sha256`; a sibling or parent `deviations.md` may name the current hash.

## Lifecycle
- Frozen at merge. A change after the first registered run needs: manifest regenerated, plus a deviation entry in
  every affected result folder naming the new hash.
