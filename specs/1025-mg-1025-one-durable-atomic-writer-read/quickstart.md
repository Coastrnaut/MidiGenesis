# Quickstart: validate MG-1025

Prerequisite: the lead has reported MG-1018 done; MG-1023 is implemented on the branch.

1. Build `agent-ninja-release` through the build token (-j 8, below-normal, `-DMODE=try`).
2. `ctest --preset agent-ninja-release -R "^core\.util_(save_atomic_(faults|kill|race)|read_limited|paths)$" -j 4
   --timeout 900` -> 5/5 pass.
3. Byte identity: `ctest ... -R "project|smf|midi|golden|^core\.r6_studio" -j 4 --timeout 900` -> unchanged.
4. `ctest ... -R "^(governance|docs)\."` -> only the four known round8/integ failures.
5. Kill case leaves no running child: the harness kills the child tree on timeout; the test fails if the marker never
   appears within 30 s.
