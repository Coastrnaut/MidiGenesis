# Quickstart: MG-445 Timeline comparison

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.timeline_compare|test_timeline_compare_panel|test_timeline_view|core.timeline_"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R timeline_compare
```

Expected: all pass; `core.timeline_compare` prints `timeline_compare_check: OK`; existing `test_timeline_view` unchanged.
