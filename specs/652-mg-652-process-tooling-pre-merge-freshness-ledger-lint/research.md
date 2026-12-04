# Research: MG-652 process tooling

- Decision: blob comparison through one `git cat-file --batch-check` call. Rationale: a prototype over all 641 pass
  features (2431 blobs) took 1.5 s; per-file `git diff` calls would take minutes. Alternatives: `git diff --name-only
  <rev> <branch>` per feature (used only by the frozen check, scoped to Round 6 features).
- Decision: scope = features touched by the branch, `--feature`, and MG-644+. Rationale: 139 Round 1-5 pass features
  have spec directories created after their gate (historical, predates the rule); enforcing them would refuse every
  merge. Alternative: `--all` reports them.
- Decision: start time in `{spec_dir}/started.json`. Rationale: agents never write the ledger (preamble P2); the lead's
  `set`/`record` copies it. Alternative: write the ledger from speckit_feature.py (refused by P2).
- Decision: `include()` per-area files. Rationale: `add_subdirectory` changes the current binary directory (default
  test working directory), variable scope and the directory `TESTS` property used by the final environment block.
- Decision: UX inventory freshness = Markdown equals `render_md(inventory.json)`. Rationale: Qt-free and fast; the JSON
  itself is checked against the live studio by the existing `ux.inventory_drift` test.
- Decision: golden = `tests/fixtures/**`, `*golden*`, `*.expected.*`. Rationale: RP-167 lists golden conflicts in
  `tests/fixtures/mcp/interop/*.expected.jsonl`; all pinned fixtures live under tests/fixtures.
- Decision: coexist with the chore's no-reopen guard (`--reopen-owner` appends a note) and wording note
  (`wording_note.blobs`). Rationale: both are owner decisions of 2026-12-04; the lint counts the note as a reason and the
  checks accept a valid wording note.
