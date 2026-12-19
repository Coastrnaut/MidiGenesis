# Quickstart: Library export batch counts (MG-1511)

Prerequisite: a Release build of `mg_evidence` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0169[.]ac03_export_batch_counts$"`; expected: passed.
2. By hand on song folders of a dev run (never out/r6-holdout or MidiGenesis-out): `mg_evidence library-export --songs RUN/songs --out LIB --batch b1 --json`; expected output in
   [contracts/cli.md](contracts/cli.md), fields in [data-model.md](data-model.md).
