# Quickstart: MG-3850

Build `mg_core_tests` and `mg_qt_tests`, then:

```text
ctest --preset agent-ninja-release -R "^core\.archive_container_zip64$"          # planted 32-bit fields, every run
ctest --preset agent-ninja-release -R "^(core\.archive_container_zip64_large|test_workspace_archive_large)$" --timeout 3600
```

The large tests need 8 GiB and 14 GiB free in the temporary folder; with less they pass and print "skipped" with the
free and needed space. Both delete their files.
