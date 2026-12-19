# Data model: MG-1879

- **AlbumHook**: `source` (album track id), `track` (track name), `figure` (the steps), `notes` (6), `statements`
  (occurrences in its own song), `bars` (first statement, 1-based first and last bar), `heldOut` (bible figure).
- **AlbumHookLinkPlace**: `song` (album track id), `track` (name), `barFirst`, `barLast` (1-based), `form`
  (prime | inverted | retrograde; target only).
- **AlbumHookLink**: `hook` (index), `from` place, `to` place, `chanceRate` of the target song.
- **AlbumHookLinkReport**: `songs` (id, measured, hooks), `hooks`, `heldOut` count, `links`; schema
  `mg.album.hook_links/1` and the fixed note.
