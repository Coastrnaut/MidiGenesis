# Data model: MG-616 Example corpus repair

No product data model changes. The feature edits fixture data owned by the test suite.

## Corpus manifest entry (`tests/fixtures/mgl/corpus/corpus.json`, existing, version 1)

| field | type | rule |
|---|---|---|
| file | string | relative path under the corpus directory; unique |
| kind | `song` or `exercise` | unchanged |
| family, purpose | string | unchanged |
| seed | integer | unchanged (1) |
| midi_sha256 | 64 hex chars | SHA-256 of the SMF written for the seed-1 compile; updated only for repaired songs |

## Corpus plan (`songs/*.mgl`)

Mutable lines in this feature: a TRACK's `REGISTER lo..hi`, `ENGINE id`, engine parameters (`PARAM`/`DENSITY` as the
grammar already allows) and section-level `IN SECTION { ENGINE ... }` overrides. Immutable: title, KEY, TEMPO, METER,
SECTIONs, HARMONY, THEME, track names, roles, SECTIONS lists, PROGRAM.

Validation: parses with zero errors, formatter round trip is byte-identical, preview and compile give notes only,
duration 285-315 s, hard gate passes, each LEAD-role track span <= 24 semitones.

## Pre-repair fixture (`tests/fixtures/round5/pre-repair/pre_repair.json`, new, version 1)

| field | type | rule |
|---|---|---|
| purpose, source | string | why kept; path and commit it was copied from |
| entries[].file | string | file beside the manifest |
| entries[].seed | integer | 1 |
| entries[].text_sha256 | 64 hex | SHA-256 of the plan text with CR removed (LF bytes as stored in git); detects edits |
| entries[].midi_sha256 | 64 hex | the pre-repair corpus pin; the copy must keep compiling to it |

Lifecycle: created once before the repair; never edited; consumed by MG-620.

## Hash change record (evidence only, `.autonomy/evidence/MG-616/hash-changes.md`)

song, old `midi_sha256` (main 01480aaf), new `midi_sha256`, reason (which lines changed and which rule failed).
