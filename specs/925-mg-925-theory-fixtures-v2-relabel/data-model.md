# Data model: MG-925

- **V2Inputs**: `v1Dev` (file name -> bytes of tests/r6/theory/fixtures/dev), `definitionsV2Sha256`,
  `amendment1Sha256`, `amendment2Sha256`.
- **Output FileMap**: `dev/<pid>.notes.json`, `dev/<pid>.label.json` (158 each) and `manifest.json`
  (`mg.theory.fixture_manifest/2`: definitions v1/v2, amendments A1/A2, base_manifest_sha256, generator, files,
  set_sha256, counts).
- **Label v2** (`mg.theory.fixture_label/2`): the version 1 label plus definitions_version 2, definitions_sha256,
  base_label_sha256, changes (C1-C12, A1, A2), files (notes only), base_files, expected (definitions sha replaced),
  expected_absent, rules_not_applicable, case_v2.
