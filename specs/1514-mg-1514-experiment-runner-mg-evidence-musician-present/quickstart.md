# Quickstart: Song report section source and deltas (MG-1514)

Prerequisite: a Release build of `mg_evidence` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0171[.]ac01_section_source_and_deltas$"`; expected: passed.
2. By hand on song folders of a dev run (never out/r6-holdout or MidiGenesis-out): `mg_evidence song-report --chart attempt-2/chart.mgchart --before attempt-1/chart.mgchart --dialect funk`; expected output in
   [contracts/cli.md](contracts/cli.md), fields in [data-model.md](data-model.md).
