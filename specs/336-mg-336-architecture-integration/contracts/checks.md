# Contract: architecture checks (MG-336)

## scripts/edit_paths_check.py

```text
python -I scripts/edit_paths_check.py [--root DIR]
```

Reads docs/round3/architecture/edit-paths.md (table with columns Kind, Edit path, Entry file, Entry symbol, Service
operation, Actor). Checks: every entry file exists under the root; every entry symbol occurs in its file; every
service operation is one of commit, restore, createBranch, checkpoint, create; every change kind named by
`changeKindName` in src/workspace/service.cpp appears in the Kind column. Prints
`edit_paths_check: OK (<rows> paths, <kinds> change kinds)` and exits 0; otherwise one `ERROR ...` line per problem
and exit 1; exit 2 when files cannot be read.

## Architecture rules (docs/architecture/dependency-rules.json, ADR 0008)

| Rule | Kind | Meaning |
|---|---|---|
| storage-no-gui-network | include | src/workspace_qt and its headers include no Widgets/Gui/Network/provider headers |
| wscli-no-gui-network | include | src/cli_ws includes no Widgets/Gui/Network/provider headers |
| storage-links-core-sql-only | link (transitive) | mg_workspace_qt links no Qt Network/Widgets/Gui, mg_qtsupport or mg_gui |
| wscli-links-no-gui-network | link (transitive) | mg_ws_cli, midigenesis_ws, midigenesis_ws_mcp link none of those |
| workspace-writes-service-only | construct | store write operations (insertRevision, setBranchHead, insertBranch, insertCheckpoint, insertWorkspace) only in the service and storage implementations |
| workspace-open-hosts-only | construct | SqliteWorkspaceStore::open / openWorkspaceDirectory / ProjectLock::tryAcquire only in the adapter, the studio document and the workspace command line |

The core layer additionally covers src/workspace, src/pianoroll, src/timeline and include/midigenesis/{workspace,
pianoroll,timeline}, so the existing core rules (no Qt, no network, no outer layers) apply to them.
