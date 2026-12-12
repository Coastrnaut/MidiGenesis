# Quickstart: MG-3441

1. `cmake -DROOT=<repo> -DWORK=<scratch> -P tests/r6/agent_slot/slot_cmake_test.cmake` prints
   `r6_agent_slot_cmake: OK` with the MG-3441 PASS lines (refused, tip unchanged, slot unchanged, contained kept,
   new from main).
2. `ctest --preset agent-ninja-release -R "r6_agent_slot"` passes both slot tests.
