# Contract: mg_evidence giga-select

`mg_evidence giga-select --csv CSV --midi-root DIR --map MAP --rules RULES --lakh-root LAKH --lakh-corpus CORPUS
--lakh-rest REST --lakh-artist-keys KEYS --lakh-lastfm TAGS --out-dir OUT [--jobs N] [--overwrite] [--json]`

- TAGS: the Last.fm export (track, tag, value lines) for the Lakh industrial tag (amendment 16).
- KEYS: MG-3704's artist_keys.tsv (every MSD track's artist key), for the MSD-wide T1/T2 labels of G3.

- CSV: the GigaMIDI metadata CSV (pinned sha256 68d92dde…). MAP: giga-genre-map-v1.tsv (ed04c8e2…). RULES:
  research-lakh.md (0a62bada…, amendment 18). A difference refuses (exit 5) before any MIDI file is read.
- LAKH: the Lakh folder (msd_tagtraum_cd2c.cls, tagtraum-cd2/msd_tagtraum_cd2.cls). CORPUS and REST: MG-3704's
  corpus.tsv and rest.tsv.
- Writes OUT/corpus.tsv: header `# path	md5	track	score	fold	artist_key	lead_track	lead_median_pitch	lead_name	source	genre	tier	file_sha256`,
  one row per kept file in ascending md5 (track empty, source `giga`); OUT/lead_map.tsv (MG-3704 form); OUT/selection.json
  (schema `mg.giga.selection.v1`); OUT/combined_corpus.tsv: the Lakh corpus rows (source `lakh`, genre and tier T1/T2/T3)
  then the kept Giga rows, the 13 columns plus industrial_tag (0/1) and artist_group (the amendment-12 group id: the
  variant form, or the key when the variant is empty), final folds: `rows`, `kept`, `removed` {reason: n}, `removed_by_genre` {reason: {genre: n}},
  `kept_by_genre` {genre: {G1,G2,G3: n}}, `dedup` {md5_lakh, content_lakh, content_giga}, `folds`, `inputs` {sha256s},
  `lead`, `industrial_tag` {lakh_files, giga_files, files, artists}, `corpus_sha256`, `lead_map_sha256`, `combined_rows`, `combined_folds`, `combined_corpus_sha256`,
  `artist_variants` {groups, keys_in_groups, non_ascii_groups, separator_table_sha256, groups_split_across_folds_before, groups_split_across_folds_after (0),
  moved_lakh_files, moved_lakh_artists, moved_giga_files, moved_giga_artists}, `research_pins`, `set` ("known released songs"), `attribution`. The worker count is not recorded, so outputs are identical across --jobs values.
- Exit: 0 written; 2 usage; 3 I/O; 5 validation (pin mismatch, bad map, repeated md5, missing CSV column, output inside a
  Git working tree); 7 an output exists without --overwrite.
- Never writes a path, md5, artist or title into selection.json.
