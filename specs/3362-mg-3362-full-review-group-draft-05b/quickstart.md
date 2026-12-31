# Quickstart: MG-3362

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "^backlog\.mg3362\."`. It runs the shipped controls on the full design,
   made once, the planted controls and the rules on written numbers.
3. CLI: `ctest --preset agent-ninja-release -R "^cli\.studio_lab_sweep$"`.
4. By hand: `midigenesis studio lab sweep --control complexity --json` prints the 5 x 8 x 3 report. Exit 0 means
   `responsive` in every preset; exit 5 names the preset where it is not. A second run gives the same bytes.
