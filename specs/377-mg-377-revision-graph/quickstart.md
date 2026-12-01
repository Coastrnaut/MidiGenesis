# Quickstart: MG-377 Revision graph

Prerequisites: Windows x64, MSVC, Qt 6 (for the SQLite test), presets from CMakePresets.json.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "revision_graph|test_workspace_versions|workspace_service|workspace_document_bridge"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R revision_graph
```

Expected:
- `core.workspace_revision_graph_standalone` prints `workspace_revision_graph_check: OK`: the service-built fixture is
  intact with the oracle counts; every damaged record set yields its finding code; backwards/sideways head moves and
  duplicate revisions are refused with the head unchanged; a failed commit leaves head and version count unchanged;
  ancestor and common-ancestor answers equal the oracle.
- `test_workspace_versions` (Qt, SQLite on a temporary directory): the same head guard and the graph check after
  reopening the database.

Contract: [contracts/revision-graph.md](contracts/revision-graph.md). Data: [data-model.md](data-model.md).
