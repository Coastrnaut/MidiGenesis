# Quickstart: MG-3952

`ctest --preset agent-ninja-release -R "^ai\.prompt_|composer|mg3385|cli\.prompt"`: all pass.

By hand: `midigenesis generate --prompt "techno with 1/16 hats" --out a.mid` prints no stated metre and makes 4/4;
`--prompt "a song in 0/4"` prints one conflict line that names 0/4.
