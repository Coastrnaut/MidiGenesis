# Quickstart: Cleanup space report keeps reuse fragments (MG-1516)

Prerequisite: a Release build of `mg_evidence` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0171[.]ac04_cleanup_reports_space_keeps_reuse$"`; expected: passed.
2. By hand on song folders of a dev run (never out/r6-holdout or MidiGenesis-out): `mg_evidence fragments mark --workspace SONG --name riff-a.mid && mg_evidence fragments cleanup --workspace SONG`; expected output in
   [contracts/cli.md](contracts/cli.md), fields in [data-model.md](data-model.md).
