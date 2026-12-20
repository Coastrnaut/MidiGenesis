# Quickstart: Fresh isolated workspace per study cell (MG-1764)

Prerequisite: a Release build of `mg_evidence` and `mg_evidence_g005` (agent-ninja-release).

1. Run the acceptance test: `ctest --preset agent-ninja-release -R "^backlog[.]cap_0290[.]ac01_apply_fresh_isolated_workspace_study$"`;
   expected: passed.
2. By hand on a scratch folder (never a recorded study, out/r6-holdout or MidiGenesis-out): plan a dev definition with
   `kit plan`, run it with `kit run`, and read the `started` lines of `attempts.jsonl`: each names `work/<cell id>`, its
   cache and the listing hash of a fresh folder ([contracts/cli.md](contracts/cli.md), [data-model.md](data-model.md)).
3. `kit replay` the run: every cell `equal`, `refused_receipts` 0.
