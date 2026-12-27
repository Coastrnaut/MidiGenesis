# Research: MG-2473

## R1 Criss-cross construction
- Decision: hand-built records through `RevisionGraph::fromRecords`; sequences r1=1, r2=2, r3=3, m4=4, m5=5, h6=6,
  h7=7; m4 parents (r2, r3), m5 parents (r3, r2). Rivals {r2, r3}; MG-377 rule picks r3.
- Alternatives: building through WorkspaceService merges (rejected: merges refuse some shapes; the pure graph is the
  unit under test).

## R2 Audition without audio
- Decision: the Qt-free transport state used by take_comp_check.cpp; no device.

## R3 Restart without a process restart
- Decision: a second SessionService on the same in-memory store stands for the restart, as orchestration_tasks_check.cpp
  does (tests/core/CMakeLists.txt:565).
