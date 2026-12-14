# Try it: MG-3561

With a copy of a song workspace whose sections are known (`studio lock list`):

1. `studio lock add --kind section --section Chorus`, then store a key change before the Chorus that still holds there: refused, the song keeps its version.
2. Give the old key back at the first bar of the Chorus in the same change: stored.
3. Unlock, change, lock: three versions. Undo three times, redo three times: all work.
4. A song with two sections "Chorus": `--section Chorus` lists both, `--section "Chorus, bar 17"` locks the second; unlock it alone while the first is locked.
5. Ten workspaces without locks: the program from before and after give the same version and content fingerprints.

Tests: `locked_bars_workspace_check`, `section_place_check` (written, run only at the one full run).
