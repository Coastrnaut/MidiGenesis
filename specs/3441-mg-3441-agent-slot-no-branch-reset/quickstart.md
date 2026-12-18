# Quickstart: MG-3441

1. `cmake -DROOT=<repo> -DWORK=<scratch> -P tests/r6/agent_slot/slot_cmake_test.cmake` prints
   `r6_agent_slot_cmake: OK` with the MG-3441 PASS lines (refused, tip unchanged, slot unchanged, contained kept,
   new from main).
2. `ctest --preset agent-ninja-release -R "r6_agent_slot"` passes both slot tests.

## Evidence of the deferred run (T008)

2026-12-18, Windows Release, slot-7 (branch feat/mg-3434-3465-tooling from main 6e8dba723; the code landed on main earlier):

governance.r6_agent_slot_cmake passed (13.69 s) and governance.r6_agent_slot_refusals passed with MG_LEDGER (15.23 s). The `^(governance|docs)\.` sweep is no longer part of the agent run (cycle-time rule 2 as amended by owner decision 96); the gate runs the product guards. Log: MidiGenesis-tmp/f-programme/slot7-targeted14.log.
