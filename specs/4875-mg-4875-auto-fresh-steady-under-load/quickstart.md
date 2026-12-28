# Quickstart: MG-4875

Build `midigenesis_studio` (after gate 6), then through the test token:
`ctest --preset agent-ninja-release -R "^cli\.group4\.auto_fresh_end_to_end$" --repeat until-fail:20 -j 8 --timeout 900`.
Expected: 20 of 20 pass; each log shows "kill: K of N starts killed, F runs stored" with F above the finished starts.
