# Quickstart: MG-3589 (no real calls)

1. Build Release via the build token.
2. `ctest --preset agent-ninja-release -R "core.ai_verbs|gui.ai_verbs"` (offscreen).
3. Expected: every contract row passes on the stored replies in tests/fixtures/ai_verbs; request bytes equal the stored
   expected texts; Undo restores the base hash; sibling occurrences unchanged.

## Evidence (T017)

Run 2026-12-18 02:27-02:50 EST on branch fix/pregate-ticks (origin/proto/1217 022bec9ac plus spec ticks; product
code identical to 022bec9ac), slot-2 Release build (agent-ninja-release), QT_QPA_PLATFORM=offscreen, through the test
token: `ctest -R "^(governance|docs|core|gui|mcp|ai|cli)\.|^test_" -j 8 --timeout 900`. Result: 100% passed, 2081 of
2081, 0 failed; 1 skipped by its own condition (mcp.export_musicxml_xsd). Log: slot-2 build/pg-3588-3589.log, copy at
MidiGenesis-tmp/f-programme/pregate-ticks-ctest-20261218.log.

Quickstart tests, each passed: core.ai_verbs, test_ai_verbs_gui (gui.ai_verbs), core.proof_d_cases,
test_proof_d_cases, test_simple_mode. Audit rows: tests/test-audit.tsv already holds a row for each of them
(AUDIT-03053 core.ai_verbs, AUDIT-03057 core.proof_d_cases, AUDIT-03060 test_ai_verbs_gui, AUDIT-03066
test_proof_d_cases, and test_simple_mode), so no row was added.
