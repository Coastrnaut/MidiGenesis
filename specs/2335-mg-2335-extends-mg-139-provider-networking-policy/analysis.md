# Specification Analysis Report: MG-2335

Run 2026-12-22 (spec-ahead agent) over spec.md, plan.md, tasks.md and the constitution (3.1.0).

| ID | Category | Severity | Location(s) | Summary | Recommendation / disposition |
|----|----------|----------|-------------|---------|------------------------------|
| C1 | Coverage | MEDIUM | spec.md FR-009; tasks.md T005 | No test case checks that a tool-time refusal names no URL user info and that the source reads only `network/*`. | Fixed: T005 adds a URL with `user:pw@` whose refusal text must not contain `user` or `pw`, and T003 states the keys read. |
| C2 | Coverage | MEDIUM | spec.md FR-011; tasks.md T005 | "Read once per request, never cached" had no measurable check. | Fixed: T005's planted source counts calls; the count must equal the number of requests handed to the transport. |
| U1 | Underspecification | LOW | tasks.md T005 | The allowlist case uses `https://api.example.test`; it relies on the planted resolver running before the MG-3774 live-call guard (llm.cpp:326-333) so no real lookup and no live call happens. | Fixed: T005 notes the reliance and asserts `refuseLiveCall` is never reached because the planted resolver returns an empty list. |
| I1 | Inconsistency | LOW | spec.md Assumptions; plan.md Splits | Both name the GUI wiring as a split; consistent. ClaudeConnectService is out of scope in the plan but not in the spec. | Fixed: spec Assumptions adds that the person-started connect check keeps its own one-shot settings. |

**Coverage Summary**

| Requirement | Has task? | Task IDs |
|---|---|---|
| FR-001 | yes | T002, T003, T006 |
| FR-002 | yes | T003, T005 |
| FR-003 | yes | T007, T008 |
| FR-004 | yes | T005, T009, T012 |
| FR-005 | yes | T013 |
| FR-006 | yes | T011, T012 |
| FR-007 | yes | T003, T005 |
| FR-008 | yes | T017 |
| FR-009 | yes | T003, T005 |
| FR-010 | yes | T005, T012 |
| FR-011 | yes | T005, T006 |
| FR-012 | yes | T008 |
| SC-001..SC-005 | yes | T005, T013, T012, T017, T014 |

**Constitution alignment**: no issue (Qt-free core untouched, offline default kept, no resend or switch, privacy).

**Unmapped tasks**: none (T001 RESUME, T015/T016 registration and governance).

**Metrics**: 12 functional requirements, 5 success criteria, 17 tasks, coverage 100%, ambiguity 0, duplication 0,
critical 0.

**Next action**: ready for `/speckit-implement` by a build agent (not run here).
