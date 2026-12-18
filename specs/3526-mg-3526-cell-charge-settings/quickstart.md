# Quickstart: MG-3526
1. Build Release; `ctest --preset agent-ninja-release -R "core\.factory_(cells|run)"`.
2. Expect: every attempt record of the planted mock run has a complete bench part; `--check` refuses the planted
   incomplete line, the cut last line and the empty file; old lines are counted.
