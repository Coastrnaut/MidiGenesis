# Contract: mg_evidence listening-check

`mg_evidence listening-check --packet DIR --key-dir DIR [--json]` - read-only, renders and writes nothing.

- Exit 0 pass; 5 fail with one or more of `listen.check.key_inside`, `listen.check.forbidden_path`,
  `listen.check.files`, `listen.check.format`, `listen.check.hash`, `listen.check.codes`, `listen.check.balance`,
  `listen.check.brief`, `listen.check.lanes`, `listen.check.mapping`, `listen.check.provenance`, `listen.check.leak`.
- Leak findings name the listener file and the field kind (arm, lane, brief, seed_label, source_path, source_sha256,
  build_branch, build_commit, bin_manifest_sha256, version, section_label); never the value. Strings under 4 characters
  are listed `not_scannable`.
