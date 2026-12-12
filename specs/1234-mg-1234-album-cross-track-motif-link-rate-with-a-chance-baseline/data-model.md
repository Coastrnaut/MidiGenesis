# Data model: Album links

- **AlbumLinkOptions**: `draws` (1..10000, default 200), `seed` (default 20261212), `topLineOnly` (default false; used by the
  planted failure).
- **AlbumLinkSong**: `song`, `measured`, `reason`, `figures` (different held-out figures), `heldOut` (different figures left
  out), `linked`.
- **AlbumLink**: `steps` (four pairs of interval and timing class) and one `place` per song: song, track index and name, voice,
  bar (from 1), start tick.
- **AlbumLinkReport**: `outcome`, `reason`, `songs`, `motifs` (name, held out or too short), `rate`, `chance` (mean, low, high,
  mean figures per draw), `rateOverChance`, `verdict`, `links` (at most 100), `linkCount`.
- Rule: at least two songs with a figure, else `not_measured` and no number.
