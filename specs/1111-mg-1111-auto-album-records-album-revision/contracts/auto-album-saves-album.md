# Contract: auto album saves an album (MG-1111)

## `studio auto album` (midigenesis_ws), exit 0
- Result mg.auto.album_run/1 as before plus `album: {"revision": "a<n>-<hash>", "number": n}` when the brief has tracks.
- After the command: `album duplicates`, `album check`, `album arc`, `album relations`, `album sequence`,
  `album motif-map` and `album export` read the stored album as head (no `--album` needed).
- Stored album: tracks in brief order; `tracks[i].branch` = id of branch `result.track_branches[i]`.
- Main's head unchanged (`main_unchanged` true); no promote record.
- Failure of the album write: the album store's code (ws.album.*, ws.service.read_only) with its exit; branches and log
  records written before stay.

## Decision log
- `album_stop` evaluation = result minus `checks` (as before), now including `album` without `revision` (`{number}`;
  the token hashes per-workspace branch ids). Record count unchanged.

## E32 step list
- Part 2, per unit after a successful `auto_album`: `album check --project P` (unit `<unit>|album`, step `album`),
  then `album duplicates` (unit `<unit>|duplicates`) as before.
- Replay (`mg_evidence entry analyze --entry E32`): an `album` call for `<unit>|album` right after the unit's
  `auto_album` is consumed (refusal = exclusion of `<unit>|album`, as any call); its absence is accepted.
