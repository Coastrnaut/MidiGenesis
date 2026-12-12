# Research: MG-1038

## R1 Product overlap rule
- Decision: document and test the existing V3 rule (spec FR-001; smf.h comments, `resolveSameKeyOverlaps`); no change.
- Rationale: changing it changes SMF bytes and needs a new export version (plan section 3.5); AC03 asks for a documented
  rule with no silent loss, which V3 already gives with a report.

## R2 Program-change rule
- Decision: the stored program is solicited (planning note open question 3, default yes); one tick-0 program per
  melodic track, drums only when non-zero, others only from stored controls.
- Alternatives: an export option without program changes: deferred to F22/F23 (no request yet, byte change risk).

## R3 Where the product test lives
- Decision: `tests/export/smf_contract/` with a program in `mg_core_tests` (plan entry file list).
- Rationale: the runner convention (MidiGenesisTestRunners.cmake); the oracle stays a separate executable.

## R4 Clip helpers
- Decision: none in smf.cpp; section clips are built in the export pack (MG-1040) on composition data.

## R5 Comparing product and oracle notes
- Decision: line form `track/pitch/onset/duration/velocity` at 480, multiset by sorting (clarification 1); the oracle
  JSON is turned into that form by the CMake driver with `string(JSON)`.

## R6 Order with MG-1025
- Decision: implement after MG-1025 lands its I/O move in smf.cpp (S12); spec, plan and tasks are done now
  (pipelined rule).
