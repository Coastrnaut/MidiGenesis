# Contract: rescue note (MG-1624)

- `midigenesis_ws export DIR --out F` (mid, mgproj, json): the line `not_kept: <text>` on the error stream; the `--json` result gains
  `"not_kept": {"other_versions": a, "other_branches": b, "pending_proposals": c, "saved_drafts": d, "unreadable_drafts": e,
  "complete": true, "text": "..."}`. Archive: unchanged.
- `studio snapshot --project DIR --out F`: `output.not_kept` as above. With `--input` there is no such field.
- `studio export --project DIR --format mgproj --out F`: `not_kept` as above in the answer, not in the written manifest and not in a dry
  run. The formats mid, musicxml, package, production, wav and archive have no such field.
- When the note can't be made: `not_kept: could not be built: <message>`, and `"not_kept": {"error": code, "text": "could not be built: ..."}`.
  The export's exit code stays 0: the file was written.
- Exported bytes and the stdout text line are unchanged.

Texts:

- Something counted: "This file holds only this version's music. 3 other versions, 1 draft or other branch, 1 saved song-text draft and 1
  pending proposal stay only in the song workspace; export a whole-song archive (.mgarchive) to keep everything." Only counts above zero are
  named; one single thing "stays". The empty first version is in `other_versions`; as the only other version it is not named.
- Nothing found: "This file holds this version's music. No other versions with music, saved song-text drafts or pending proposals were found in the song
  workspace; anything else there (briefs, prompts, settings) is not in this file."
- Not sure (after either of them, without the "No other versions with music" sentence): "1 saved draft there could not be read." when that is known, and
  "There may be more than was counted: keep the song workspace."
- Window: "Recovery copy written: <file>. <note>" and "The song was exported. <note>"; when the note can't be made, "What stays only in the song folder could
  not be counted: <message>" in its place.
