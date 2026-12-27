# Research: MG-2436

## R1 Reusing the schema-4 downgrade
- Decision: copy the statements from test_workspace_sqlite.cpp ~507-521 with a source comment.
- Rationale: editing the gated MG-323 test to share a helper would change a passed feature's test.
- Alternatives: a shared header (rejected for that reason).

## R2 Where the title lives
- Decision: `workspace.title` (sqlite_store.cpp ~261, ~1339), read back through `WorkspaceService::info().title`.

## R3 Planted copy
- Decision: overwrite the title on a file copy with the lossy text; the shared comparison must name the difference.
