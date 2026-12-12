# Data Model: MG-1235

- **BibleArmSong**: `id` (album track id), `plan` (MGL text; used when the provider answers empty).
- **BibleArmOptions**: `songs` (>= 1, else `album.bible_arm.songs`), `bible` (optional; set = shared-bible arm),
  `seed` (compile seed, same for every song and both arms), `model` (request label), `system` (base system text).
- **BibleArmSongResult**: `track`, `bible_id` (string or null), `request_hash` (64 hex), `song_sha256` (64 hex of the
  MIDI file), `applied` (subset of [`key`, `tempo`], in that order), `key` and `tempos` after the bible.
- **BibleArmResult** (`mg.album_bible_arm/1`): `arm` (`shared_bible` | `no_bible`), `bible_id` or null, `songs`.
