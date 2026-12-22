# Quickstart: MG-3851

```text
ctest --preset agent-ninja-release -R "^(core\.archive_deflate|test_workspace_archive_compact|core\.archive_|test_workspace_archive)"
```

`core.archive_deflate` prints the vectors decoded and the planted streams refused; `test_workspace_archive_compact`
prints the snapshot size, the stored archive size and the compact archive size.
