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

## Implementation notes (slot-7, 2026-12-12)

- Done: the counting rule already has its C++ home, `mg_evidence sources check` with tools/evidence/sources/rule-v1.json
  (MG-1017); this feature adds the proof on the real paper, governance.r8_citations_rule_parity (one run on 2026-12-12 before the no-test rule, with another slot's build of mg_evidence: 392 counted links, 392
  provenance-gated, 80 reasons, 0 differences), and records the base figures in
  tests/r6/paper/citations/baseline-recount.json. The test compares both rules live instead of with the recorded file, so
  research may edit the literature files without breaking it. The 10 files integrate.py writes are hashed around the run.
- Parked until X06 and research's merge (MG-1121): T006-T008, the switch of the recount test and the source pins.
  tests/evidence/sources/dispositions.tsv (MG-1017) keeps scripts/experiments/citations.py, which loads integrate.py, as
  the parity oracle and in the release step until X06.
- Parked with them: T009/T010, the SOURCES.md -> sources.md rename. The file is research's, its generator
  (docs/lab/paper/tools/build_sources.py) writes the old name, and the new name belongs to research's merge wave.
