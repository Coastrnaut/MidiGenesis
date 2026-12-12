# Quickstart: stated genre (MG-1396)

1. Add `GENRE POP` under the MGL line of a plan and compile it with `--project song.mgproj`.
2. `midigenesis analyze song.mgproj --brief brief.json` shows the `genre` block.
3. Write `GENRE POPP`: `midigenesis mgl validate` refuses it and suggests `pop`.

Test: `ctest -R mgl.genre` (run deferred to the final test run).
