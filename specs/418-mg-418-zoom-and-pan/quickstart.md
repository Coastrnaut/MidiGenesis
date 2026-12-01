# Quickstart: MG-418 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|timeline" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_|timeline" -j 16
```

Expected: `pianoroll_navigation_check: OK`; `test_layered_roll_navigation`, `test_layered_roll_navigation_scale125`,
`_scale150` and `_scale200` passing (Qt display scale factors emulated offscreen); earlier tests unchanged.
Contract: [contracts/navigation-contract.md](contracts/navigation-contract.md).
