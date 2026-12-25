# Converge MG-1374
Date: 2026-12-24 · Branch: feat/group-21-roles (slot-8) · Outcome: part (US1 and US2 built and green; US3 not built)
Test log: C:/GIT/MidiGenesis-tmp/slot8-g21/t3.log (after the integ/rolling merge 635d5b5629; 132 of 133 passed, the failure is MG-2464 ac01).

| ID | Entry-point caller (file:line chain) | Test | Gap |
|----|----|----|----|
| FR-001..003 | role tool loop `orchestration/roles/role.cpp` (cut reply with a tool call is never run; one attempt in the ledger) | backlog.cap_0088.ac01_partial_tool_call_never_applied | - |
| FR-004/005 | `specialists/specialist_util.cpp:159`, `theorist.cpp:443`, `melody_specialist.cpp:222` call `stepOutputLimit` `role.cpp:345` | backlog.cap_0088.ac02_configured_role_limit_sent | `roleProviderBudget` (`role_configuration.cpp`) sets the configured flag but has no product caller: a person's configured limit reaches a role only through callers that build the budget themselves |
| FR-006/007 | `role.cpp:499-500` source (configured, step_default, provider_max; budget_left from the loop guard); `provenanceToJson` `role.cpp:386` `output_limits` | ac02 (ledger reservedOutputTokens equals the sent limit) | - |
| FR-008..012 | not built (US3: conservative input bound, input_bound_unknown, redacted_thinking allowed per ruling R168) | - | open: US3 tasks stay open |
| FR-013 | mocks and committed fixtures only | both tests | - |

Golden note: every sent role provenance now carries `output_limits` (an added key). No golden file in the slot changed in the targeted runs;
the gate's golden tests are the check.

## Acceptance (AC-2)
```
PATH   library: a role step (specialist_util.cpp:159) through askProvider with a configured budget
INPUT  bass role with a configured output limit of 1024; provider max 2048; an unconfigured role
SEES   provenance output_limits [{tokens 1024, source configured}]; provider_max when capped; step_default 400 unconfigured
STORED the ledger reservation reserves exactly the sent limit (reservedOutputTokens)
KILL   not applicable (mock provider, ledger in memory)
NOT    the hidden 400 default sent although a limit is configured (planted-1374-limit-source-always-default.patch turns backlog.cap_0088.ac02 red, 4 failures: 'commentary step: provenance names 1024 configured', 'tool loop: one configured limit per turn', C:/GIT/MidiGenesis-tmp/slot8-g21/plants/red-B-ctest.log; green after revert, C:/GIT/MidiGenesis-tmp/slot8-g21/plants/green-ctest.log)
TEST   backlog.cap_0088.ac02_configured_role_limit_sent
```
