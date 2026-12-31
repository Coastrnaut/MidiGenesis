# Quickstart: MG-1315 validation

Offline: planted folders under the test's temporary directory named `OneDrive`, `Dropbox` and a plain one; no sync
client, no network share (the share case is checked on the Qt-free path only).

After the build agent has built `mg_core_tests` and `mg_studio_tests` (Release, through the build token):

```powershell
$env:QT_QPA_PLATFORM = "offscreen"
cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(backlog\.cap_0029\.|test_mg1315_synced_open_notice$|core\.composer_quickstart$|test_session_view_restore$)"
```

Expected:

- `backlog.cap_0029.ac01_warn_project_synced_cloud_folder` prints `synced_open_notice_check: OK` (A, A, B gives 2 notices; local
  and classic give 0; share names the share; the planted every-open tracker gives 3 and is rejected; spellings of one
  path count once).
- `test_mg1315_synced_open_notice` passes (studio window: open A twice and B, 2 notices with count 1, texts name the File menu
  action; the notice action opens the export action).
- Existing quick-start and view-restore tests unchanged.

Contract: [contracts/synced-open-notice.md](contracts/synced-open-notice.md).
