# Implement start record

- Base: main a1369a447 (2026-12-12), group branch `feat/mg-1112-1122-docs-moves` (F43, cleanup lane), slot 7.
- Start condition "after the experiments end" is met: research ruling section 175 (`docs/lab/research-review-audit/rulings-2026-12-10.md`
  on research/paper at ee87bc88f, 2026-12-12 afternoon) gives the end-of-evidence verdict ("the last evidence line has
  ended"), after the owner's early end of the experiments ~13:20 EST (deviation item 66, main 4b82dbc2a,
  `docs/lab/paper/v2/closing-records-2026-12-12.md`).
- Predecessors that are not yet recorded pass on main (MG-1099, and where listed MG-1018, MG-1053, MG-1086, MG-1087,
  MG-1113) are not blockers under the slot rules: disjoint files, divergence noted here; the lead records them on a
  later gate.
- Records, registration files (`tools/ledger/repath.cpp` list), deviation records, frozen records, evidence and holdout
  paths are not touched. Gated spec text is not edited; this file is the start note.

## Parked (slot-7, 2026-12-12)

Not implemented in this group. Spec drift: tasks T001/T002 name tests/r6/r7/reproduce_check.py, which no longer exists on main (the Round 7/8 C++ moves replaced it; the reproduce tracks now run through tools/evidence/reproduce_track.cpp and tests/evidence). The tasks need an analyze pass that re-targets the tests to the C++ suites before implement, and the schema bump v1 -> v2 (kReproduceTrackSchema) needs a check that no frozen pin or recorded run folder names v1. Readers of docs/lab/paper/v2/reproduction-rules.md on main are all cite-only comments (python_math.h, r7_stats_check.cpp, runtime_pins.h, the runtime-pin JSON rules) except kReproductionRules in tools/evidence/reproduce_track.h, which opens it.
