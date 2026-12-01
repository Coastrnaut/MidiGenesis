# Quickstart: MG-378 Revision metadata

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "revision_metadata|test_workspace_versions|workspace_service|revision_graph"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "revision_metadata|workspace_service"
```

Expected: `workspace_revision_metadata_check: OK` - every version of the all-operations fixture matches the oracle
table; every graph node is attributable; invalid providers are refused with the head unchanged; no stored payload
contains the sentinel, key-like or e-mail-like text; a tampered payload is reported as `ws.service.metadata`.
`test_workspace_versions` reads the same metadata after reopening the SQLite file.

Contract: [contracts/revision-metadata.md](contracts/revision-metadata.md).
