# Quickstart: Issue report keeps heard excerpt (MG-1512)

Prerequisite: a Release build of `mg_evidence` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0170[.]ac01_issue_report_keeps_excerpt$"`; expected: passed.
2. By hand on song folders of a dev run (never out/r6-holdout or MidiGenesis-out): `mg_evidence issue-report add --song SONG --author ana --text "snare too loud" --from 4.5 --to 9 --renderer "FluidSynth 2.4 GeneralUser GS"`; expected output in
   [contracts/cli.md](contracts/cli.md), fields in [data-model.md](data-model.md).
