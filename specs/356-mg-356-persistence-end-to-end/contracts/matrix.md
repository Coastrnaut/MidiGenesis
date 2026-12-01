# Contract: MG-356 persistence matrix

- `mg::test::persistenceFingerprint(ws::WorkspaceStore&) -> Result<Json>` (tests/support/persistence_fingerprint.h).
- Child: `workspace_e2e_child <db> <stage>`; stages `brief intent dispatched receipt candidate approved undone edited`;
  output one line `READY <stage> <fingerprint json>`; exit codes 1 (step failed), 2 (usage).
- Test: per stage, reopened fingerprint == acknowledged; request log lines unchanged by reopen/export/import; attempt
  state as in data-model; imported fingerprint == acknowledged.
