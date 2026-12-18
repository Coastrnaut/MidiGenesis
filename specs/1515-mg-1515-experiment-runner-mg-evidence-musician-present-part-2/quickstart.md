# Quickstart: Failed run cause class (MG-1515)

Prerequisite: a Release build of `mg_evidence` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0171[.]ac02_failed_run_cause_class$"`; expected: passed.
2. By hand on song folders of a dev run (never out/r6-holdout or MidiGenesis-out): `mg_evidence run-report --songs RUN/songs --failed-only`; expected output in
   [contracts/cli.md](contracts/cli.md), fields in [data-model.md](data-model.md).
