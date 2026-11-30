# Quickstart: MG-191

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|arrangement"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "mcp|core"
```

Expected: `test_mcp_arrangement` passes (seven roles, registers, density, orchestration preview, templates, transitions, scoped
apply and refusals); `core.mcp_standalone` prints `MG-191 arrangement: ...`.

Manual: open the seven-role plan, call `arrangement.roles` (7 roles), then `arrangement.apply` with
`changes: [{"track":"PAD","mute":true},{"track":"LEAD","transpose":-12}]` → `scope.changed` = [LEAD, PAD], five parts unchanged.
See [contracts/arrangement-tools.md](contracts/arrangement-tools.md).
