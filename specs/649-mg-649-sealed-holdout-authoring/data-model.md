# Data model: Sealed holdout authoring

## Brief (`briefs/brief-NN.md`, NN = 01..30)

Plain prose, 20..200 words (the sealed set uses 23..72). States some targets in words and leaves others unstated. No artist or song names.

## Target sidecar (`sidecars/brief-NN.targets.json`)

Valid against `tests/fixtures/r6/brief-targets.schema.json`.

| Field | Type | Rule |
|---|---|---|
| schema | string | const `midigenesis.r6.brief_targets.v1` |
| brief_id | string | pattern `^[A-Za-z0-9_-]+$`; equals the brief file stem |
| tempo_bpm | target | value integer 30..300 |
| metre | target | value string pattern `^[1-9][0-9]?/(1|2|4|8|16)$` |
| key | target | value string pattern `^[A-G](#|b)? (major|minor|dorian|phrygian|lydian|mixolydian|locrian)$` |
| length_bars | target | value integer 1..512; equals the sum of section bars |
| sections | target | value non-empty ordered array of `{name: string, bars: integer >= 1}` |
| hints | object (optional) | `genre`, `mood` strings (prose descriptors, not targets) |

A target is `{ "value": <typed value>, "stated_in_text": <boolean> }`; no other keys.

## Holdout song (`songs/song-NN.mgl`, NN = 01..12)

MGL 1 text written from the MGL documentation; original material. Validity checked at unseal by R6-235.

## Hash file (`tests/fixtures/r6/holdout/sealed.sha256`)

See [contracts/sealed-sha256-format.md](contracts/sealed-sha256-format.md). 72 file lines + 1 set line.

## Authoring record (`.autonomy/evidence/MG-649/holdout-authoring.json`)

See [contracts/authoring-record.md](contracts/authoring-record.md).

## Lifecycle

authored (out/r6-holdout) → sealed (hash file committed, before batch 5) → unsealed by R6-235 after R6-230 (copied into the repository and verified). A hash mismatch at unseal is never repaired.
