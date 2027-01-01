# Quickstart: MG-5385

Prerequisite: a Release build tree (docs/guides, build guide) with `mg_studio_tests` and `mg_qt_tests`. The window tests run offscreen (`QT_QPA_PLATFORM=offscreen`).

1. `ctest --preset agent-ninja-release -R "^backlog\.mg_5385\.|^backlog\.mg_1641\.|test_studio_backup|test_restore_upgrade_copy|^backlog\.mg4049\."`: all pass.
2. By hand, with a COPY of a song's backup folder only: change some bytes in the middle of the copied song file, then File > Restore
   Backup as New Workspace. The refusal offers Salvage restore; Enter closes it. Salvage into a new folder: the report has the text of the
   [contract](contracts/salvage-window.md). Open the new song: File > Salvage Report shows it again.
