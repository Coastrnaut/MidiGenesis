# Quickstart: MG-1616 ZIP64 slice

Build `mg_core_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^core\.(archive_container_zip64|workspace_archive_standalone)$"
```

Expected: `archive_zip64_check: OK`. The `full` test `core.archive_container_zip64_large` writes a 4.2 GiB archive in the
temporary folder (or prints "skipped" under 8 GiB free).
