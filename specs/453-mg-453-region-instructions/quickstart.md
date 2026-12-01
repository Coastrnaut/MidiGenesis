# Quickstart: MG-453 Region instructions

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.region_instructions|test_region_instruction_panel"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.region_instructions
```

Expected: `region_instructions_check: OK`. See [contracts/region-instructions.md](contracts/region-instructions.md).
