# Data model: MG-146
- **Gate manifest**, from `scripts/run-gates.ps1`:
  - `run_id`, `source_revision`, `worktree_dirty`, `kind?`;
  - `steps[{name, command, exit_code, log, log_sha256}]`.
- **Ledger feature**: unchanged schema. The rules read `checks[]`, `evidence[]` (manifest paths), `source_revision`, `spec_path`, `predecessors`, `real_validation{state, note}`, `notes[]` and `divergence`.
- **Owner-review report**: a Markdown file with these sections:
  - blocked features (id, name, blocker);
  - real-validation sub-gates that are pending or blocked (id, scope, state, note);
  - autonomous decisions (id, the divergence and the notes that mention "not owner approval", "lead", "autonomous" or "blocked on").
