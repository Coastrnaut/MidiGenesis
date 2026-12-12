# Research: MG-1219

- Decision: keep the nine-column `index.csv`; separate the CLI arm (`claude-cli`) and append ` --backend cli` to the command column.
  Rationale: research readers (docs/lab/keep_songs.py, the evidence integrity and equivalence tools) read the fixed columns; a separate arm meets owner Q5 (never pooled).
  Alternatives: a `backend` column and a new index version (gap analysis C5) - rejected for reader churn; recorded as divergence D-1219-1.
- Decision: compare fullsong on `report.final.hash`, stage draft hashes and window lists, note and track counts.
  Rationale: these are fixed by the answers; times, revision ids and wire fields differ by design.
- Decision: parity answers come from the existing `--mock yes` script, which feeds both the API mock adapter and the CLI fakes (MG-1215 `installCliMocks`).
  Rationale: equal answers by construction; no new fixture.
