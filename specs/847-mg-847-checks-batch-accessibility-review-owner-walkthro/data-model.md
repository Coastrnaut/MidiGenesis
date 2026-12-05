# Data model: MG-847

- **Planted case**: label, the document text (or manifest mutation), optional record files; expected verdict "fails".
- **Parity case** (tests/repo_check/parity/r6-271.json): `case`, `old` and `new` objects each with `exit`, `defects`
  (count of defect lines) and `defects_digest` (first 16 hex of sha256 of the sorted defect lines). Equal old/new required.
- **Screenshot manifest** (.autonomy/evidence/MG-302|MG-609/native-*/manifest.json): unchanged schema_version 1 as the
  Python build wrote it (shots, inventory_coverage, round4_coverage, counts, storage, ...).
- **capture-run.json** (raw folder, outside git): `exit`, `registry_changed_and_restored` (always [] now), `output`
  (last 20 lines).
