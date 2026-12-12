# Research: MG-3444

Read on 2026-12-12 at db4cb7b6b; the ledger on `research/paper` was identical.

- **R1 Current file.** 771 items; pending 563, done 187, superseded 20, in_progress 1; no repeated id; `parent` on 519
  items, four of them with several ids (RP-660, RP-661, RP-776, RP-777), all existing; all 20 superseded items have
  `superseded_by`. All rules of the spec pass today. `current` is null, so FR-003 asks for the field, not for a value.
- **R2 Home.** Decision: a new subcommand of `mg_repo_check`. `research-register`, `source-register` and
  `research-review` check engineering's source register, another file with other rules; `mg_ledger` writes the
  engineering ledger and must not know research ids; `mg_evidence` is missing in builds without the research tools, so
  its tests would not run everywhere.
- **R3 One subcommand for four features.** They share the ledger path and the list of ids; four subcommands would
  repeat both.
- **R4 Path change.** `--ledger` overrides the constant; the move to `.autonomy/research-ledger.json` is a one-line edit.
