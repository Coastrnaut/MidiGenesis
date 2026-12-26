# Quickstart: MG-4922

Prerequisite: a Release build. Everything runs offline in new temporary folders.

1. `ctest --preset agent-ninja-release -R "backlog.mg_4922"`: a song with 2,000,000 controller points is saved in a song folder, opened, exported, checked and imported. Expected: all points are there.
2. `ctest --preset agent-ninja-release -R "core.project_limits"`: the refusals of project file, journal and kept edit, the journal's tail, and the message above 64 MiB. Expected: every earlier file unchanged.
3. The tests from before: `-R "archive|project|journal|kept|envelope|blob"`. Expected: no change.
