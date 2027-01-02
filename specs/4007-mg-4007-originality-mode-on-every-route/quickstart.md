# Quickstart: MG-4007

After the build in the branch's own tree:

- `ctest --preset agent-ninja-release -R "screen_mode|mg4007" -j 8` : three tests pass.
- Neighbours: `ctest --preset agent-ninja-release -R "mg5009|screen_|r6_screen|r8_360|r8_361|originality|toolsafety|tools_catalog" -j 8`.
- By hand: open a song with an inner tune, add the tune as a reference on the page "Originality", choose All tracks together, run and export. The page and
  `originality_screen.json` both say "hit" and name the mode `combined`. See [contracts/screen-mode.md](contracts/screen-mode.md).
