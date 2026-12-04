# Contract: per-revision provenance

- Every revision written by this build carries `compiler`, `fpMode`, `buildType`, `engineVersion` equal to this build's
  `--version --json` values.
- Command contract revision JSON: `"provenance": {"buildType": ..., "compiler": ..., "engineVersion": ..., "fpMode": ...}`;
  each value a string, `unknown` when not recorded.
- Store refusal: any value empty or > 64 bytes -> `ws.store.constraint`; nothing committed.
- Schema 10 (migration `0010_revision_build_provenance.sql`); a schema-9 (or older) workspace upgrades in place, opens
  read-write, head token unchanged, old revisions `unknown`.
- Portable history: known values written as `compiler`, `fp_mode`, `build_type`; unknown values omitted.
- Reproducibility manifest: `build` object identical to `--version --json` of the exporting `midigenesis`.
