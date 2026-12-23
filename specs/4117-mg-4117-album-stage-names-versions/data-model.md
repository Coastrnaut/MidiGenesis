# Data model: MG-4117

## Record mg.album.stage/3 (adds to version 2)

| Field | Meaning |
|-------|---------|
| album_head | token of the head album revision when the record was written |
| songs_read | "newest version of each song" |
| songs[].song_version | the song version measured ("rev_..."); only when realised |
| songs[].bible_sha256 | the bible of the album revision that stored that version; 64 hex, or "unknown"; a missing song keeps the record's bible |

## SongSource (input of addStageVersions)

| Field | Meaning |
|-------|---------|
| version | measured version, absent when the track has no song |
| bibleSha256 | absent = unknown |

songSources(history, album, measuredVersions): per track, measured version from the branch head; bible from the first
history revision whose same-id track has `song.revision == version`.

## Reader rules

- v1, v2: as before (every receipt names the record's bible, else other_bible).
- v3: every realised receipt has a song_version string; bible_sha256 is the record's, another 64-hex sha or "unknown";
  album_head and songs_read are strings.
