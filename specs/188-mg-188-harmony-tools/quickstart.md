# Quickstart: MG-188

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "mcp|harmony"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R mcp
```

Expected: `test_mcp_harmony` passes (known examples, lock refusals); `core.mcp_standalone` prints `MG-188 harmony: ...`.

Manual: `harmony.modulation {"from":{"tonic":"C","scale":"major"},"to":{"tonic":"G","scale":"major"}}` → pivot, ends D7 → G;
`harmony.cadence {"type":"deceptive","seed":1}` → ends V → vi.
