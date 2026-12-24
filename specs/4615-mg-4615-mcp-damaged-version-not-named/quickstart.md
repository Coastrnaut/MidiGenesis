# Quickstart: check MG-4615

1. Release build of the branch in a build slot (needs midigenesis_ws_mcp and mg_qt_tests).
2. `ctest --preset agent-ninja-release -R "backlog.mg_4114|mcp" -j 8` with QT_QPA_PLATFORM=offscreen.
3. Expected: the non-head damage slots answer `private.refused` with no version id, date, name or part; standard error names the damage.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4615-context-back.patch (the tools answer the damage error as before, `withheld`
   left empty): only the new slots turn red.
