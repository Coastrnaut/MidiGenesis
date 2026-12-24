# Quickstart: check MG-4597

1. Release build of the branch in a build slot; `QT_QPA_PLATFORM=offscreen`.
2. `ctest --preset agent-ninja-release -R "project_header" -j 8`
3. Expected: with the route chosen (settings file with chosen=true, no Claude Code program started) the providers element names
   Claude Code and has no "Offline" and no "nothing is sent"; unchosen it is as before.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4597-header-ignores-cli.patch (skip the new entry): only the FR-006 test turns red.
