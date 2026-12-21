# Quickstart: MG-3814

Build `mg_studio_tests` and `mg_core_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac03_|test_archive_import_progress$|test_studio_backup$)|r6_archive|archive_import|workspace_restore|workspace_archive|archive_near|archive_zip64"
```

Expected: a completed import names six steps in order and reaches 100%; a stop in each step leaves nothing beside the
archive and the next import to the same name works.

## Fail check (2026-12-21)

importArchiveAsNewWorkspace (src/workspace/archive_import.cpp) with every stop answer ignored: `test_archive_import_progress`
fails in `progressThenCancelInEveryStep` and `escapeAndCloseCancel` ("Imported 122 checked versions" instead of the
cancelled message). Ignoring only the answer of the first step changes nothing, because the request to stop stays and the
next step ends the import. The same tests pass with the code restored.
