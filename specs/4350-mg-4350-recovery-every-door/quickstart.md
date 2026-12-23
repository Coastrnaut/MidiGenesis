# Quickstart: MG-4350

Build (after the lead's go), from slot-7:

    cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=6 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_studio_tests

Run:

    cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -DSLOTS=3 -DMAX_WAIT=3000 -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "test_mg4350|test_studio_recovery|test_mg4049"

Expected: test_mg4350_recovery_every_door passes 4 of 4 (see contracts/doors.md); on today's code (red run)
startScreenRecent, newSongWay and draftBranchClose fail with the messages in the test, startupWorkspace passes.
Planted faults (patches in C:/GIT/MidiGenesis-tmp/spec-handover/, never committed): the question installed only with
`--workspace` -> startScreenRecent fails; no emit of `workspaceAttached()` -> newSongWay fails; `attachImpl` always on
main -> draftBranchClose fails. Logs: C:/GIT/MidiGenesis-tmp/spec6-logs/slot7/4350/.
