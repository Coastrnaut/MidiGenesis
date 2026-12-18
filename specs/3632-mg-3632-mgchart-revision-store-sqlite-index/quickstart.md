# Quickstart: MG-3632

Build Release (agent preset), then run the feature's tests:

```text
ctest --preset agent-ninja-release -R "^(core\.revision_store_(recovery|lease)|core\.revision_lineage_osf|workspace_qt\.revision_index_rebuild|governance\.qt_free_core)$"
```

| Test | Shows |
|---|---|
| core.revision_store_recovery | a crash before and after each durable boundary of a first and a later selection, a corrupt child receipt, a verified commit that fails revalidation, a retried verified transaction, and the correction record (SC-1, SC-6) |
| core.revision_store_lease | sibling workspaces racing from one parent (exactly one wins in 20 runs), a stale promotion after a rollback to the same bytes, rollback with digest equality (SC-3) |
| core.revision_lineage_osf | the O-S-F lineage; the private step moves neither the trusted pointer nor the 9A allowance (SC-4) |
| workspace_qt.revision_index_rebuild | delete and rebuild the index: same answers for siblings, aliases and failures (SC-2) |
| governance.qt_free_core | the store stays in the Qt-free core (FR-8) |

Every store section hashes the installed reference before and after (SC-5). All fixtures are synthetic and offline.

There is no CLI command for the store yet (the tasks.md note names F25 for the CLI and MCP parity work), so there is no
step to run by hand.
