# Contract: studio listen packet | unblind

`studio listen packet --config FILE --packet DIR --key-dir DIR --bin-manifest FILE --build-branch NAME
--build-commit SHA [--renderer fluidsynth|osc] [--json]`

- Exit 0 ok; 2 usage; 3 I/O; 5 validation (`listen.validation`, `listen.pool_mismatch`, `listen.input_hash`);
  7 refused (`listen.forbidden_path`, `listen.key_inside`, `listen.exists`, `listen.bin_manifest`,
  `listen.renderer_unavailable`, `listen.mixed_renderer`). Clipping fails the build (exit 5, `listen.clipping`);
  a render, encode or loudness failure exits 5 `listen.render_failed`; on either the packet folder stays empty.
- Stdout/JSON: seeds, config sha256, part_a_n, o_on_side_a, part_b_n, lanes_present, duplicates_dropped,
  selection_sha256, mapping_sha256, key_sha256, packet_manifest_sha256, provenance label. Never a code-to-song line.
- Writes: packet folder (FR-015), key folder (`key.json`, `build.log`, `provenance.json`; `staging/` removed after copy).

`studio listen unblind --packet-id ID --key-dir DIR --sheet FILE --locked-sha256 H [--of-record] [--json]`

- Refusals: `listen.sheet_changed`, `listen.limitation_changed`, `listen.packet_id`, `listen.sheet`,
  `listen.not_owner_run` (with --of-record). Writes only `results.csv`, `counts.json` beside the key.
