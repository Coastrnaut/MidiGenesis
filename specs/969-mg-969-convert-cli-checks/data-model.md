# Data model: MG-969

- **Converted file record**: old path, new source, program name, CTest names, registration file, subject, guard (old,
  new), assertion floor, evidence files (`<stem>.assertion-map.md`, `<stem>.mutation-cases.txt`, `<stem>.mutation.log`).
- **Removal proof** (`mg_unittest_parallel.removal-proof.txt`): command run, scope, hits (each a comment line with its
  rewording), test-list hits (must be 0).
- **Honesty reason edit**: entry id, keys removed, keys or `match` added, reason text; one per conversion commit.
- **Property snapshot**: as MG-966 (`<test>\t<property>\t<value>`), main and branch, for the 13 names and the three
  metre generate tests.
- **Pinned fixture list**: tests/fixtures/r6_export/*, tests/fixtures/album/*, docs/metrics/metric-registry.json with
  sha256 recorded at T003 and rechecked at the end.
