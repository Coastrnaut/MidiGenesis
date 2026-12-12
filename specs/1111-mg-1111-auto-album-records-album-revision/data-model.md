# Data Model: MG-1111

## AlbumRun (mg.auto.album_run/1) additions
- `album` (object, present when the run had at least one track):
  - `revision` (string): album revision token "a<number>-<sha256>".
  - `number` (integer >= 1): album revision number.
  - In the `album_stop` record evaluation only `number` is kept (the token hashes per-workspace branch ids).

## Stored album revision (mg.album.revision/1, existing)
- `album`: the brief's mg.album/1 album; for track i (album order) `branch` = id of the branch `track_branches[i]`.
- `base`: previous head token or none; `author`: person; `reason`: "studio auto album run N".

## E32 step-list call (steps.json, existing shape)
- `{unit: "<brief>|<guard>|<seed>|album", step: "album", call: n}` between the unit's `auto_album` and
  `<unit>|duplicates` calls; optional for the replay.
