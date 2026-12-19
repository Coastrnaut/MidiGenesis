# Quickstart: Branch from a favourite without stopping playback

Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R ac05_branch_create_keeps_playing_take`. Expected:
pass; the test plays a take, creates a branch from a named version, and checks the active branch, the unchanged playback
snapshot and event log, the written records, and refusals.
