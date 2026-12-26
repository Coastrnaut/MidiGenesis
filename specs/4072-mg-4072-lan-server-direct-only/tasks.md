# Tasks: A request to an approved LAN server never goes through a proxy, and every non-public address range is refused

**Input**: specs/4072-mg-4072-lan-server-direct-only/ (spec.md, plan.md, research.md, data-model.md, contracts/policy.md)
**Tests**: required by the spec (each acceptance criterion with a planted fault).

## Phase 1: Setup

- [X] T001 Write the planted-fault patch (MG_PLANT_4072_LOOPBACK_ONLY, MG_PLANT_4072_RANGE_LEFT_OUT, MG_PLANT_4072_EMBEDDED_IGNORED) in the scratchpad, never committed, against src/qt/netpolicy.cpp

## Phase 2: Foundational

- [X] T002 Declare `bool requestGoesDirect(const PolicyDecision&)` in include/midigenesis/qt/netpolicy.h with a comment naming MG-1196 and MG-1365

## Phase 3: User Story 1 - A song request to my LAN model server goes straight to it (P1)

Goal: requests the policy admitted as `net.ok_loopback` or `net.ok_local_profile` never use a proxy; `net.ok_allowlisted` keeps this computer's proxy settings.
Independent test: the proxy-choice case in tests/qt/test_local_compatible.cpp.

- [X] T003 [US1] Implement requestGoesDirect in src/qt/netpolicy.cpp (true for `net.ok_loopback` and `net.ok_local_profile` only)
- [X] T004 [US1] Replace the loopback comparison at src/qt/llm.cpp:348 with `requestGoesDirect(out.decision)`; update its MG-1196 comment; nothing else in llm.cpp
- [X] T005 [US1] Add case lanServerNeverUsesAProxy in tests/qt/test_local_compatible.cpp: with the stand-in proxy as application proxy, the decision for an approved LAN server (192.168.1.20:1234, Local only) goes direct and the stand-in proxy has 0 connections; loopback goes direct; an allowlisted remote host does not (control)

## Phase 4: User Story 2 - An approved host name that leads to a reserved address is refused (P2)

Goal: the ranges of contracts/policy.md are non-public; NAT64/6to4 take the answer of the IPv4 address they carry.
Independent test: the range rows in tests/qt/test_endpoint_policy.cpp.

- [X] T006 [US2] Extend isNonPublicLiteral in src/qt/netpolicy.cpp: 0.0.0.0/8, 192.0.0.0/24, 198.18.0.0/15, 240.0.0.0/4 (with 255.255.255.255), fec0::/10; 64:ff9b::/96 (low 32 bits) and 2002::/16 (bits 16-47) judged by the carried IPv4 address
- [X] T007 [US2] Add case reservedRangesAreRefused in tests/qt/test_endpoint_policy.cpp: one resolved row per range and form giving `net.resolved_private`, two public carried rows passing, and literal rows giving `net.private_address`

## Phase 5: User Story 3 - Every refused spelling and the failed lookup name their exact reason (P3)

Goal: no "any code" row; `net.dns_failed` through the transport.
Independent test: the spelling table and the dns case in tests/qt/test_endpoint_policy.cpp.

- [X] T008 [US3] Give the four "" rows of the spelling table in tests/qt/test_endpoint_policy.cpp their exact codes (mapped-loopback, mapped-private-remote, hex-private-remote, percent-host) and make the table compare every code; add one refused spelling so it holds at least 15
- [X] T009 [US3] Add case dnsFailedThroughTransport in tests/qt/test_endpoint_policy.cpp: guardedPostJson with a planted resolver that returns nothing gives `net.dns_failed` and the network-object count does not move

## Phase 6: Polish

- [X] T010 (2026-12-24: plan.md Results, logs in C:/GIT/MidiGenesis-tmp/spec-handover/4072-plants-run-2026-12-24/) Build mg_qt_tests, run `^(test_endpoint_policy|test_local_compatible|test_netpolicy)$`, apply each planted fault, rebuild, run, revert; fill plan.md Results
- [X] T011 Converge with a table of each FR, SC and AC, the code line and the assertion read (gate 4c review 2026-12-25: converge.md holds the table of each FR, SC and AC with the code line and the assertion; test_endpoint_policy, test_local_compatible, test_netpolicy passed in gate 4c test-product.log)

## Requirement map

| Requirement | Tasks |
|---|---|
| FR-001, FR-002, FR-007 | T002-T005 |
| FR-003, FR-004 | T006, T007 |
| FR-005 | T008 |
| FR-006 | T009 |
| FR-008 | T005, T007, T009 (planted stand-ins only) |
| SC-001..004 | T005, T007, T008, T010 |

## Dependencies

T002 before T003/T004. US1, US2 and US3 are independent after T002 (US2 and US3 touch only netpolicy.cpp's range rule and the
test file). T010 after all. [P]: T005 can be written beside T006-T009 (different test files).

## Phase 7: Convergence

- [ ] T012 Run lanServerNeverUsesAProxy (tests/qt/test_local_compatible.cpp) in the form that asks the transport itself for an approved LAN server behind a stand-in proxy (skipsProxy in the result of guardedPostJson, refused before any network object), name its log, and turn it red with plant 4072-loopback-only, with a saved log per FR-001, SC-001, SC-004 (partial)
- [X] T013 Correct converge.md's FR-001 row: its evidence was the policy function, not a transport call with 0 connections at the stand-in proxy per FR-001 (contradicts)
