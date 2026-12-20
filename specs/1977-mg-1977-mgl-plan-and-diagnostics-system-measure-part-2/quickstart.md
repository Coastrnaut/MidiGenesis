# Quickstart: Plan artist-name scan (MG-1977)

Build mg_core_tests and run the test (agent build through the build token, see CLAUDE.md):

```text
cmake --build --preset agent-ninja-release --target mg_core_tests
ctest --preset agent-ninja-release -R "^ai\.plan_artist_scan$"
```

Expected: `plan_artist_scan_check: OK`. The test plants synthetic names only.
