# Quickstart: MG-510

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "candidate_export|candidate_decisions_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R candidate_export
```

Expected: `candidate_export_check: OK`. Exports go to a temporary folder under the build tree. See
contracts/candidate-export.md.
