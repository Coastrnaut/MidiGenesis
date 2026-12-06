# Data model: MG-882

- **Label fix** (generator table row): passage id -> list of (rule_id, voices, tick, severity, evidence). Applied to
  a C2 relabel: `expected` gains the findings (schema mg.theory.finding/1, label_source construction,
  definitions_sha256 version 2, bar/beat from tick); the rule leaves `expected_absent`; `changes` gains `A1`.
- **Manifest** (mg.theory.fixture_manifest/2): new key `amendments` = {"A1": {"path", "sha256"}}; `files` and
  `set_sha256` regenerated. Counts unchanged (158 labels).
- **Known label defects** (reference test): version 2 entry becomes `{}`; stale-entry rule unchanged.
- Validation: a label never lists a rule in both `expected` and `expected_absent` (existing invariant).
