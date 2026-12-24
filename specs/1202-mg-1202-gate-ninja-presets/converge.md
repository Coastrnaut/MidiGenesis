# Outside converge: MG-1202

- Date: 2026-12-24
- Commit: 8d6b3e0d23
- Batch: groups-1378-g3 (decision 446, dialogue A, A3; group-brief 5b)
- Reader: outside converge sub-reader (built none of this group)
- Outcome: **gaps**

Tests: names and labels from ctest-8d6b-names.tsv; results from join-r1-product.log (product guards, slot-5 at 8d6b3e0d23).

Entry point (tooling, not the studio): `cmake -DGATE_ACTION=run -DGATE_PRESET_FAMILY=windows-msvc-ninja -P cmake/gate.cmake`
(documented docs/guides/build.md:598) and `cmake -P cmake/gate_family_parity.cmake`; `mg_repo_check gate-evidence`
(tools/repo_check/checks/gate_evidence.cpp).

| Item | (a) Caller | (b) Registered test, labels, result | (c) Text checked |
|---|---|---|---|
| FR-001 preset_family after kind | cmake/gate.cmake:1437 (_gate_write_manifest) | governance.gate_preset_family_manifest (full;tier_fast;tier_gate) **not in the gate** (label full; not in join-r1-product.log) | - |
| FR-002 resume refusal | gate.cmake:1246 | same, not in the gate | refusal text checked by that test (CI only) |
| FR-003 install/cpack keep VS family | gate.cmake step commands | same, not in the gate | - |
| FR-004 pins-digest.txt | gate.cmake:1691-1704 | same, not in the gate | - |
| FR-005..FR-010 parity comparison | cmake/gate_family_parity.cmake | governance.gate_family_parity (full;tier_fast;tier_gate) **not in the gate** | report text checked (CI only) |
| FR-011 docs | docs/guides/build.md:591-598 gives the Ninja gate command and the candidate-commit rule | - | **gap (low)**: the parity command and the G-R8-10 precondition are in no live reader (docs/lab/engineering/process/regression-and-ci.md, named by T016, is gone) |
| FR-012 planted CTests | tests/governance/CMakeLists.txt:395-397 | both tests registered, labels include full | **gap (medium)**: listed as dropped from the gate in docs/lab/engineering/fast-gate-scope.md:370-371 |
| FR-013 gate-evidence accepts Ninja manifests | gate_evidence.cpp (selftest mode :9, :672) | **no registered test** named governance.gate_evidence / *_negative at 8d6b3e0d23 | **gap (medium)** |
| SC-001 Ninja batch gate passes, manifest names the family | lead run | - | open task T018 (unchanged) |
| SC-002 parity over VS and Ninja runs of one revision | lead run | - | open task T019 (unchanged) |
| SC-003 10 planted classes | gate_family_parity_test.cmake (T020) | governance.gate_family_parity, not in the gate | - |
| SC-004 default manifests unchanged | gate.cmake | governance.r6_gate_workflow_manifest_equal (full;tier_fast;tier_gate), not in the gate | - |
| SC-005 install/cpack name VS 2/2 | gate.cmake | governance.gate_preset_family_manifest, not in the gate | - |
| SC-006 gate-evidence accepts/refuses | gate_evidence.cpp selftest | not registered | gap (FR-013) |

Gaps: 3 tasks appended (Phase 9): gate scope of the two governance tests, a registered gate-evidence self-test, the
FR-011 doc text. SC-001/SC-002 stay on the open lead-run tasks T018/T019. No money, privacy or lost-work path.
