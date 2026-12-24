# Converge: MG-1833 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (1; the only test is outside the gate, medium).

Entry point: `mg_evidence provenance-check --attempts ATTEMPTS.jsonl --plan PLAN.json --registration REG.json ...`:
tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:75 `provenanceCheckCommand()` -> tools/evidence/provenance_check.cpp:427
(P; typed input refusal :45, `not_run provenance_mismatch` :410). No other command or script calls it (operator-run check).
Test: evidence.provenance_check (tests/evidence/CMakeLists.txt:869-872, tests/evidence/provenance/provenance.cmake), labels
evidence;**full**;tier_gate: did not run in the gate (absent from join-r1-product.log). No other registered test reaches P.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001 (count, order, command lines, exits) | P | evidence.provenance_check (`full`) | **not in the gate** |
| FR-002 (requested/served model, effort) | P | same | (same gap) |
| FR-003 (timeout vs registration) | P | same | (same gap) |
| FR-004 (any drift or unchecked rule -> not_run) | P:410 | same | (same gap) |
| FR-005 (read only) | P | same | (same gap) |
| FR-006 (malformed inputs refused, no report) | P:45 | same | (same gap) |
| SC-001, SC-002 (9 planted drifts), SC-003 | | same | (same gap) |

All 8 task boxes are unticked although the code is on main. Money: this check decides whether a paid run counts as run
under its frozen plan and registered model/effort; none of that is proven in the gate (medium). Privacy/lost work: none.
