# Data model: MG-1140

- **PacketConfig** (`lp-config.json`): `pairs` (path), `lanes[]` {name, index_files[], build?}, `pool`? (path),
  `draw_seed` (u64), `order_seed` (u64), `renderer` {fluidsynth_library, fluidsynth_sha256, soundfont, approval_manifest},
  `limitation_text_file`, `report_table_file`. Validation: unique lane names; no holdout path; seeds present.
- **PairRow**: pair_id, brief_id, seed_label, f_file, f_sha256, f_rc, o_file, o_sha256, o_rc, complete (yes|no).
  Complete rows: rc 0 both, `.mid`, 64 lower-case hex, f != o; (brief, seed) unique; at most two rows per brief.
- **PoolRow**: lane, file, sha256 (`.mid` rows only used).
- **Draw**: part_a[] {trial A01.., code, pair_id, brief_id, seed_label, o_side A|B, side_a, side_b, file_a, file_b},
  part_b[] {item B01.., code, lane, file, sha256, filename}, lanes_present, duplicates_dropped, briefs_dropped,
  selection_sha256, mapping_sha256.
- **ExcerptRecord** (per WAV): L, start_bar, S, start_fraction, pad_seconds, gain_db, rms_after, peak_after, flags
  {peak_limited, silent, no_notes, lufs_undefined, section_label_truncated}, fade_in_frames 662, fade_out_frames 44100,
  wav_sha256, lufs_integrated (0.01|null), lufs_blocks_total, lufs_blocks_kept, section_status, section_label,
  section_type, section_index, section_count, section_import_warnings.
- **PairRecord**: lufs_diff_lu, lufs_pair_flag, section_type_match.
- **Key** (`key.json`, schema `mg.listen.key/1`): header {packet_id `lp1-` + first 16 hex of mapping_sha256, draw_seed,
  order_seed, fade_in_ms 15.0, lufs_method, lufs_flag_threshold_lu 1.0, limitation_sha256, report_table_sha256,
  selection_sha256, mapping_sha256, renderer, config_sha256} + draw + records.
- **ListenerManifest** (`packet-manifest.json`): files[] {name, bytes, sha256}; nothing else.
- **Provenance** (`provenance.json`, `mg.listen.provenance/1`): label, build_branch, build_commit, bin_manifest_sha256,
  executable_sha256, packet_manifest_sha256, key_sha256.
- **Sheet v2** and **Counts** (`counts.json`, `mg.listen.counts/1`): b5 §9 and §10 item 4 fields; `synthetic` flag.
- State: config committed -> draw written to key -> renders in staging -> packet copied (one mtime) -> check -> sheet
  locked -> unblind (results, counts).
