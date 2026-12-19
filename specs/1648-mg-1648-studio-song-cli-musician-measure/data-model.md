# Data model: motif discovery

- **Place**: `track` (index), `start` (tick), `position` (bar.beat.tick), `end` (tick, end of the last note), `note_ids`
  (array), `tagged` (bool: every note has a motif tag).
- **Motif**: `notes` (figure length 4..8), `pitches` (array), `places` (two or more Places that do not overlap and lie
  outside every ostinato run), `tagged` (any place tagged).
- **Ostinato**: `notes`, `pitches`, `run` (number of back-to-back places, at least 3), `start`, `position`, `end`,
  `tagged`.
- Order: by track, then start tick, then figure length descending.
