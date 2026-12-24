# Quickstart: check MG-4603

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "offline_choice_runs|offline_fallback|task_launch" -j 8` with QT_QPA_PLATFORM=offscreen.
3. Expected: the choice stores one candidate; no provider sends; after a kill before the store the task is offered again; after a
   kill after the store a second choice is refused as done.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4603-unconnected.patch (the connect removed): the test turns red.
