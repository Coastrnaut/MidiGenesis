# Quickstart: MG-351 Power-loss testing

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_powerloss" --output-on-failure
```

Expected: every kill point and simulated failure listed in the test output with "acked kept, integrity ok"; the test
passes. Hardware power cut: not performed (see research.md for the optional owner procedure).
