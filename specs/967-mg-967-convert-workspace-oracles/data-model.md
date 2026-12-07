# Data model: MG-967

- **Conversion record** (one per old file): old path, new path, CTest name, guard old/new, subject, allow-lists,
  declared assertion count, evidence files, status (pending -> converted-with-proof -> old deleted; or retained-D2).
- **Base record**: `evidence/README-base.txt`, the main sha the group merged before snapshotting.
- **Evidence files** per MG-966 data-model (assertion map with `guard:` line, mutation case file and log, property
  snapshots); plus `evidence/retained.md` listing D2 files with reason and the research decision when it arrives.
- **Fixture files** (unchanged): tests/fixtures/workspace/schema/*, tests/fixtures/album (not used here),
  docs/lab/engineering/benchmarks/round1-baseline.json and docs/catalog/fixtures.json (copied to temp, never edited in
  place).
