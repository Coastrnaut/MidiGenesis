# Quickstart: MG-481 Visualization integration

```powershell
cmake --build --preset windows-msvc-release -j 16 --target visualization_integration_check test_visualization_integration
ctest --preset windows-msvc-release -R "core.visualization_integration|test_visualization_integration"
cmake --build --preset windows-msvc-core-release -j 16 --target visualization_integration_check
ctest --preset windows-msvc-core-release -R core.visualization_integration
```

Expected: `visualization_integration_check: OK` with "views before/after reopening: 0 differences" and the history
delta printed; the GUI test passes. See [data-model.md](data-model.md).
