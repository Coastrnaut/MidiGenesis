# Quickstart: MG-608

```powershell
cmake --build --preset windows-msvc-release --target test_round4_accessibility_gate -j 6
ctest --preset windows-msvc-release -R "test_round4_accessibility_gate|round4_accessibility_gate" --output-on-failure
ctest --preset windows-msvc-release -R "test_accessibility_gate|test_accessible_naming|test_first_run_accessibility|accessibility_claims"
```

Expected: one `surface <id>: ... findings 0` line per surface (18), the report checker prints
`round4 accessibility gate: OK surfaces=18`, MG-541 tests unchanged and passing.
