# Network Policy Checklist: MG-4072 LAN server direct, reserved ranges refused

**Purpose**: Unit tests for the requirements text (proxy choice, MG-1365 ruling, ranges, exact reasons, test limits, planted faults)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text meets the item; it says nothing about the code.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 Is the proxy choice stated for every allowed decision code (loopback, LAN server, allowlisted remote)? [Completeness, Spec §FR-001, §FR-002] (reader ae11, 2026-12-23: right)
- [x] CHK002 Are all request kinds that reach a LAN server (GET, POST, streamed) named under the direct rule? [Completeness, Spec §FR-001, Clarifications] (reader ae11, 2026-12-23: right)
- [x] CHK003 Is every added range listed with its exact bounds, including 255.255.255.255? [Completeness, Spec §FR-003] (reader ae11, 2026-12-23: right)
- [x] CHK004 Is the treatment of NAT64 and 6to4 addresses carrying a public IPv4 address stated? [Completeness, Spec §FR-004] (reader ae11, 2026-12-23: right)

## Requirement Clarity

- [x] CHK005 Is it clear which reason code a literal remote host gets and which a resolved name gets for the same range? [Clarity, Spec §FR-003] (reader ae11, 2026-12-23: right)
- [x] CHK006 Is "exact reason" defined as one named code per refused spelling, with a count? [Clarity, Spec §FR-005, §SC-003] (reader ae11, 2026-12-23: right)
- [x] CHK007 Is the limit of the AC-1 test (shown on the transport's proxy choice, the LAN address never contacted) written down? [Clarity, Spec §FR-008, Assumptions] (reader ae11, 2026-12-23: right)

## Requirement Consistency

- [x] CHK008 Does the spec keep MG-1365's ruling (default "no proxy", remote hosts unchanged) without adding a proxy option? [Consistency, Spec §FR-002, Assumptions] (reader ae11, 2026-12-23: right)
- [x] CHK009 Is the MG-3906 boundary (only the proxy choice changes in the transport) consistent between spec and plan? [Consistency, Spec §FR-007, Plan Summary] (reader ae11, 2026-12-23: right)
- [x] CHK010 Do the SC counts match the FR list (7 ranges and forms, 15 refused spellings)? [Consistency, Spec §SC-002, §SC-003] (reader ae11, 2026-12-23: right)

## Acceptance Criteria Quality

- [x] CHK011 Does each ledger acceptance criterion (AC-1..3) map to a story scenario and a success criterion? [Traceability, Spec Input, §SC-001..003] (reader ae11, 2026-12-23: right)
- [x] CHK012 Is each planted fault named with the criterion it must break? [Measurability, Spec §SC-004, Plan Planted faults] (reader ae11, 2026-12-23: right)

## Edge Cases and Dependencies

- [x] CHK013 Are the out-of-scope forms (Teredo, local-use NAT64, already-refused mapped addresses) named so their absence is a decision? [Edge Case, Spec Edge Cases] (reader ae11, 2026-12-23: right)
- [x] CHK014 Is the no-outbound test rule stated with the allowed stand-ins (planted loopback servers, stand-in loopback proxy, planted resolvers)? [Non-Functional, Spec §FR-008] (reader ae11, 2026-12-23: right)
- [x] CHK015 Is the failed-lookup case required through the transport, with the network-object count named? [Coverage, Spec §FR-006] (reader ae11, 2026-12-23: right)

## Review (2026-12-22)

All 15 reviewed one by one. Fixed before ticking: CHK006/CHK010 (SC-003 said exactly 15 spellings; the range rows add more:
now "at least 15"), CHK011 (Traceability table added), CHK012 (SC-004 now names the three planted faults of plan.md). The
other twelve held as written.
