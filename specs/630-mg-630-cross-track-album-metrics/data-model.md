# Data model: Cross-track album metrics (MG-630)

All types in `mg::album` (`include/midigenesis/composer/album_metrics.h`); none persisted.

- **MotifShape**: `name`, `pitches` (MIDI, rests removed), `onsets` (whole-note offsets of the pitched notes,
  rests included), `intervals` (pitches[i+1]-pitches[i]), `searchable` (>= 3 pitched notes), `error` (MGL failure).
- **MotifForm**: prime | inversion | retrograde | retrograde_inversion.
- **RhythmMatch**: exact | scaled | free.
- **MotifHit**: `trackIndex` (album position, 0-based), `scoreTrack` (score track name), `start` (tick), `form`,
  `transposition` (semitones; hit first pitch minus the form's first pitch with the form anchored on the motif's
  first pitch), `rhythm`, `tag` (MG-615 played-theme id of the first note).
- **MotifTrackResult**: `trackId`, `searched`, `hits` (count), `byForm` (4 counts), `byRhythm` (3 counts), `tags`
  (sorted unique), `firstHits` (at most 8 hits kept as examples).
- **MotifRecurrence**: `name`, `notes`, `searchable`, `status` (searched | too_short | invalid), `tracks`
  (MotifTrackResult per album track), `tracksWith`, `recurring` (tracksWith >= 2).
- **AlbumCurve**: `id` (energy | plan_energy | tempo | density), `units`, `values` (optional per track),
  `differences` (optional per step), `directions` (string of u/d/=/?), `peak`, `trough` (optional 0-based), `range`
  (optional), `directionChanges`.
- **AlbumMetricValue**: `id`, `value` (optional), `kind` (guard | descriptor), `detail`.
- **AlbumMetrics**: `schema` ("mg.album.metrics/1"), `order` (track ids), `motifs`, `curves`, `summary`.
- **AlbumMetricSpec**: `id`, `kind`, `formula`, `units`, `direction` (what higher means, never "better").

Validation: `scores` must be parallel to the album tracks (size mismatch -> `ws.album.metrics` error); null entries
mean "no song version".
