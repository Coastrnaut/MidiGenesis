# Contract

## `midigenesis_ws check-archive FILE [--json]`

Exit 0: passed. Exit 5: failed, or refused as damaged or of an unsupported version. Exit 3: the file cannot be read or the
temporary folder cannot be used. Nothing beside the temporary folder is written.

With `--json`, `mg.archive.check/1`:

- `ok`, `archive_id`, `sha256`
- `written_by`: null or as in `mgarchive.json`; `checked_by`: the same two keys; `other_system`: true, false or null (not
  recorded)
- `takes[]`: `branch`, `revision`, `readable_without_program`, `notes`, `files[]` (name and `events[]`)
- `versions`: `compared`, `same`; `restored`: true when the restored copy opened
- `replay[]`: per branch `branch`, `reproduced`, `differs`, `failed`, `not_replayable`, `first_difference` (as in `studio
  song replay`)
- `problems[]`: `code`, `take`, `file`, `kind`, `message`
- `not_established[]`: sentences

Codes in `problems`: `take.missing`, `take.version`, `take.unreadable`, `take.notes`, `take.losses`, `version.missing`,
`version.music`, `replay.stopped`.

## Refusals (check and restore)

- `ws.archive.version`: "the archive has format 2; this program reads format 1; a newer MidiGenesis is needed". For a take file the
  message names the file.
- `ws.restore.schema`: the song data's version and the highest version this program reads.
- `ws.archive.hash`: names the file.
