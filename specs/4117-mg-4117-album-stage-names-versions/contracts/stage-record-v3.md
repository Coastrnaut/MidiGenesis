# Contract: album stage record version 3 and --check (MG-4117)

## studio album stage [--album TOKEN] [--out FILE]

Writes `mg.album.stage/3` (data-model.md). The answer adds, when TOKEN is not the head:
`"songs_note": "the songs are today's newest versions, not those of album revision TOKEN"`.

## studio album stage --check FILE [--json]

- No project is opened; `--project`, `--album` and `--out` with `--check` are refused (studio.usage.album_stage_check, exit 2).
- Readable: exit 0, result `{"outcome": "readable", "schema": "mg.album.stage/N", "songs": n, "album_revision": ...}`.
- Refused: exit 5, error code `album_stage.<reason>` (truncated, unknown_version, missing_bible, duplicate_bible,
  duplicate_field, digest_mismatch, other_bible, not_canonical) and the reader's message.
- File not readable: exit 3 (studio.io.read).

## Help

Lists the version 3 fields with their meaning, and says: "song_version is the song version that was measured;
bible_sha256 is the bible of the album revision that stored that version, or unknown."
