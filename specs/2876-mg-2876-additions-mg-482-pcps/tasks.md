# Tasks: Failover requests pass the same destination and consent checks (MG-2876)

**Input**: [plan.md](plan.md), [spec.md](spec.md)

## Phase 1: Setup

- [ ] T001 Write RESUME.md in specs/2876-mg-2876-additions-mg-482-pcps/ (state, next step), removed in the id's last commit

## Phase 2: Foundational

- [ ] T002 Add a trailing `HostResolver resolver;` to `ClaudeConfig` (empty = system lookup) in include/midigenesis/qt/claude.h and pass it as `hr.resolver` in src/qt/claude.cpp

## Phase 3: User Story 1 - The account failover request is judged like the first one (P1)

**Independent test**: `test_failover_destination` passes.

- [ ] T003 [US1] Write tests/qt/test_failover_destination.cpp: scenario 1 (401 for account A, both lookups 127.0.0.1: keys seen A,B; 2 lookups), scenario 2 (second lookup 10.0.0.5: keys seen A only; failure code `net.resolved_private`), scenario 3 (base URL `https://collector.example.net`, local-only mode: 0 requests, 0 lookups, no notice); fake keys, mock server on 127.0.0.1

## Phase 4: User Story 2 - Proof table (P2)

- [ ] T004 [US2] Run the proof-table tests (`test_consent_gate`, `test_provider_entrypoints`, `test_key_file`, `test_payload_inspector`, `test_redirect_allowlist`, `test_endpoint_policy`, `core.failover_policy_standalone`, `core.privacy_summary`, `governance.architecture`) and record the result

## Phase 5: Polish

- [ ] T005 Planted fault (SC-003): scenario 2 resolver answers 127.0.0.1 on both calls; confirm the test fails; revert
- [ ] T006 Run the Claude adapter tests touched by the seam (`test_claude_messages`, `test_key_file`, `test_cloud_regression`)
- [ ] T007 Remove RESUME.md and commit

## Dependencies

T002 before T003; T003 before T005; T004 independent.
