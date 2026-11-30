# Quickstart: MG-194 Transactional edit tools

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp"
```

Expected: `test_mcp_edit` passes (atomic apply, stale refusal, preview equals apply, undo chain, compare equals library),
`core.mcp_standalone` prints the MG-194 step, `mcp.stdio_*` goldens equal.

Manual flow (any MCP client, see [contract](contracts/edit-tools.md)): `workspace.open_session` -> `workspace.list_projects` ->
`workspace.open_project` (note `revision`) -> `edit.preview` with a patch `{"mgl_patch":1,"base_revision":"<revision>","ops":[...]}`
-> `edit.apply` -> `edit.compare` -> `edit.undo` with the candidate's revision.
