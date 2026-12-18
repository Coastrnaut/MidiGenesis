# Data model: MG-3709

- **GigaRow** (CSV): file_path, md5, music_styles_curated, music_style_audio_text_Tagtraum, _Discogs, _Lastfm,
  music_style_scraped, artist, title, audio_text_matches_sid, audio_text_matches_score. Other columns ignored
  (instrument_category never read).
- **GenreMap**: (field, casefolded value) -> label | "(none)" | "(descriptive:x)"; header `field value genre`.
- **Eligibility** -> either a drop reason (no_spotify_match, match_score_below_0_5, no_artist_or_title,
  released_no_genre) or (genre, tier G1|G2|G3).
- **ArtistCounts**: artist key -> label -> count (G1/G2 rows of the whole CSV with an artist, plus Lakh corpus files
  with T1/T2).
- **Candidate**: md5, path, artist key, genre, tier, score; after reading: missing | parse | (content hash, FileFacts).
- **Kept row**: corpus.tsv cells (contracts/cli.md).
- **Selection record**: counts only (contracts/cli.md).
State: row -> eligible -> not a Lakh MD5 -> read -> unique content -> passes 1.4 -> kept.
