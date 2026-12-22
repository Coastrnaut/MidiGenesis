# Quickstart: MG-3362

1. Build: `cmake --build --preset agent-ninja-release` (through the build token).
2. Core check: `ctest --preset agent-ninja-release -R "^backlog\.mg3362\."`. It runs the shipped controls on a reduced design
   and the three planted fixtures.
3. CLI: `ctest --preset agent-ninja-release -R "^cli\.studio_lab_sweep$"`.
4. By hand: `midigenesis studio lab sweep --control complexity --json` prints the 5 x 8 x 3 report. Expect verdict
   `responsive`, exit 0, and the same bytes on a second run.
