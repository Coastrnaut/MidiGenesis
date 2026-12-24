# Converge: MG-1506 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (3; sealed-name protection not in the gate, medium).

Entry points: `mg_evidence kit verify` and `kit recover` (amendment 001): tools/evidence/cli.cpp:117 -> tools/evidence/commands.cpp:48
`kitCommands()` -> tools/evidence/kit/kit_commands.cpp:257 `kit::rec::recordCommands()` (tools/evidence/kit/records/fidelity.cpp:504)
-> tools/evidence/kit/records/integrity.cpp:192/194 (`kit verify`, SHA256SUMS and `--bundle`, :196; real places known first, :294)
and :285 (`kit recover`); parts in tools/evidence/kit/records/bundle_parts.cpp.
Tests: tests/evidence/CMakeLists.txt:569-576 register evidence.kit_records_bundle_parts, evidence.kit_records_sha256sums and
evidence.kit_records_sealed_names, all labelled **evidence;full;tier_gate**: none ran in the gate (absent from
join-r1-product.log). The MG-1044 kit record tests that would show FR-009 (evidence.r8_kit_rec_*) are also all `full`.

| Item | Caller | Registered gate test | Gap |
|------|--------|----------------------|-----|
| FR-001 (read only) | integrity.cpp verify | kit_records_bundle_parts ("no file is written"), `full` | **not in the gate** |
| FR-002, FR-003, FR-011 | integrity.cpp list formats | kit_records_sha256sums, `full` | **not in the gate** |
| FR-004, FR-005, FR-006 | bundle_parts.cpp | kit_records_bundle_parts, `full` | (same gap) |
| FR-007, FR-010, A-001..A-005 | integrity.cpp:294, recover :285 | kit_records_sealed_names, `full` | **not in the gate (sealed-name protection)** |
| FR-008 | exit codes | all three, `full` | (same gap) |
| FR-009 | unchanged results | evidence.r8_kit_rec_verify / _recover, `full` | (same gap) |
| SC-001, SC-002, SC-003 | | the three tests, `full` | (same gap) |

Privacy/protected data: the promise that no output names a sealed (held-out) entry and that `kit recover` refuses a sealed
run folder before writing has no test in the gate (medium). Lost work: `kit recover` refusing writes through links (A-003)
is likewise only in `full` (low-medium). Money: none.
