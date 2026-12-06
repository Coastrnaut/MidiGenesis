# Data model: MG-676

## Archive entries (added)

| Entry | Content |
|---|---|
| `renders/index.json` | `mg.archive.renders/1` index |
| `renders/<rev>.mid` | SMF format 1, V3 export of the head score |
| `renders/<rev>.notes.json` | `mg.archive.notes/1` note list |

All are listed in `mgarchive.json` (`entries`: name, sha256, bytes), sorted by name.

## mg.archive.renders/1

`{schema, head_count, truncated, heads: [{branch, kind, revision, score_hash, midi, notes}]}`, heads sorted by branch
name; `midi`/`notes` are entry names; two branches with one head share files.

## mg.archive.notes/1

`{schema, revision, score_hash, smf_export_version, ticks_per_quarter, tempos: [{tick, bpm}], overlap_rewrites,
tracks: [{index, name, channel, program, notes: [{pitch, start, duration, velocity}]}]}`; track index = score track
index (SMF track index - 1); notes sorted by start, pitch, as written.

## ArchiveRenders (reader result)

index text, map entry name -> bytes; empty when the archive has no renders.

## Fixture expectation (`tests/fixtures/r6/archive/expected.json`)

`{schema: "mg.r6.archive_fixture/1", archive, archive_sha256, song, song_sha256, written_by_commit, heads: [{branch,
revision, notes, tracks, midi_sha256, notes_sha256}]}`.
