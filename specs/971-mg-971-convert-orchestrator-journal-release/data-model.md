# Data model: MG-971

- **ConvertedTest**: as MG-970; properties copied from main (pipeline and journal TIMEOUT 900; four kill-point shards PROCESSORS 2,
  no RUN_SERIAL (chore C31), TIMEOUT 3600; release TIMEOUT 900; evidence build TIMEOUT 300, PASS `evidence build <check>: OK`, argument
  `--scratch ${CMAKE_BINARY_DIR}/r6_evidence_build`).
- **KillPointDraw**: reference labels (ordered), kinds (start:, done:, atomic:, bundle:), forced points (first of each
  kind, 1-based), drawn points (`randrange(len(labels)) + 1` for seeds 1..56); 60 total.
- **KilledRun**: run folder, pause label reached or none, resume outcome, content root.
- **PlantedRepo**: folder, commits (sha, files, message), ledger, evidence-build record.
- **AssertionMapRow**, **MutationCase**, **FixtureHashList**: as MG-970.
