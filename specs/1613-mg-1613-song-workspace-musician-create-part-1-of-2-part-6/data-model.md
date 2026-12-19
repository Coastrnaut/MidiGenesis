# Data Model: Lyric prosody from the brief

- **Lyric**: lines; each line has syllables (text 1..64 bytes, stressed flag). Limits: text <= 4,096 bytes, <= 512
  syllables.
- **LyricPlacement**: notes (one per placed syllable, in order), set count, left-out count, whether stress marks were
  given, first bar.
- **SongBrief.lyrics** (optional string), **ComposeRequest.lyrics** (string, empty = none).
