# Specification Analysis Report: MG-1357

Inputs: spec.md, plan.md, tasks.md, research.md, data-model.md, contracts/transport-timing.md, constitution 3.1.0.

| ID | Category | Severity | Location(s) | Summary | Fix applied |
|----|----------|----------|-------------|---------|-------------|
| C1 | Coverage | MEDIUM | spec FR-009; tasks T009-T011 | FR-009 (hashes and manifest untouched) had an implementation note but no test case. | Added case `hashesUnchanged` to T011 and the contract; quickstart counts nine cases. |
| C2 | Coverage | MEDIUM | spec US2 scenario 1; tasks T011 | Scenario 1 names refusals by consent, offline mode and policy; the plan tested only missing consent. | `refusedHasNone` now also covers a policy refusal (https://203.0.113.1) before any connection. Offline mode refuses on the same pre-transport path and is not tested separately. |
| I1 | Inconsistency | LOW | tasks.md test regex | `test_llm.*` matched no CTest name (there is no tests/qt/test_llm*.cpp) and `test_provider_factory` is not a test in tests/qt. | The regex now names real tests: `test_provider_transport_timing`, `test_provider_latency`, `test_claude_batch_route`. |
| I2 | Inconsistency | LOW | plan Testing; tests/qt/CMakeLists.txt lines 17-20 | The tests/qt glob also registers the new file as CTest `test_provider_transport_timing`, so it runs twice. MG-1356's file does the same. | Noted in the contract. Kept as it is, because it matches the existing pattern. |
| A1 | Ambiguity | LOW | spec SC-001, SC-002 | The 400 ms thresholds run on a loaded agent machine. | No change. The lower bounds come from planted delays and are deterministic, and the upper bound (connect_ms < 400 on 127.0.0.1) has a wide margin. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|-------------|-----------|----------|
| FR-001 | yes | T002, T006, T007 |
| FR-002 | yes | T003, T008 |
| FR-003 | yes | T004, T009 |
| FR-004 | yes | T009, T011 |
| FR-005 | yes | T006, T007, T010 (plus the MG-1356 test in the regex) |
| FR-006 | yes | T004, T012 |
| FR-007 | yes | T005, T010, T013 |
| FR-008 | yes | T010, T013 |
| FR-009 | yes | T009, T011 (`hashesUnchanged`) |
| SC-001..SC-004 | yes | T010, T011 |

Constitution alignment: no issues. mg_core gets only plain optional integers. There is no network beyond 127.0.0.1 and no new send, retry or switch.

Unmapped tasks: none (T001 and T016 are process tasks).

Metrics: 9 FR + 4 SC, 16 tasks, 100% coverage, 1 ambiguity, 0 duplications, 0 critical. After the fixes, 2 medium and 2 low findings are fixed and 1 low is accepted.

Next action: ready for implement, which is out of scope for this helper.
