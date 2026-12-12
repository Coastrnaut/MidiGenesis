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

Not implemented. T001 imports the second map's rows by a lead wording note (mg_ledger wording), and the moves touch research-owned docs/lab folders; both need the lead or research first. The map is on research/paper at docs/lab/research-review-audit/agents-1210b/b1-merge-map-outside-paper.md. Rows already done here under MG-1112: docs/lab/cycles/** and docs/lab/promoted.json moved to tests/fixtures/lab/ (readers tests/tools/lab_tool.cpp and src/evolution/lab.cpp repointed); docs/lab/catalog and docs/lab/reference generated pages moved to tests/resources/generated/.
