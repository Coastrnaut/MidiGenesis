# Quickstart: MG-3814

Build `mg_studio_tests` and `mg_core_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac03_|test_archive_import_progress$|test_studio_backup$)|r6_archive|archive_import|workspace_restore|workspace_archive|archive_near|archive_zip64"
```

Expected: a completed import names six steps in order and reaches 100%; a stop in each step leaves nothing beside the
archive and the next import to the same name works.
