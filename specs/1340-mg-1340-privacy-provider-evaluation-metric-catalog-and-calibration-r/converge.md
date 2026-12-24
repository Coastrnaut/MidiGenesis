# Converge: MG-1340 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (2, low).

Entry point: `mg_evidence arm-registration check --registration FILE --dry-run FILE [--out FILE]`: tools/evidence/cli.cpp:117
`builtinCommands()` -> tools/evidence/commands.cpp:71 `armRegistrationCommand()` -> tools/evidence/arm_registration.cpp:225.
A = arm_registration.cpp. Test: backlog.cap_0054.ac01_check_paid_arm_d_registration (labels evidence;tier_gate; Passed in
join-r1-product.log), script tests/evidence/arm_registration/check.cmake (C), 18 planted fixture pairs.

| Item | Caller | Registered gate test | Promise text checked | Gap |
|------|--------|----------------------|----------------------|-----|
| FR-001 | A:49-62 read and validate | cap_0054.ac01 (k-0, no-cells, dup-brief, wrong-schema: exit 3, C:75-79) | - | none |
| FR-002 | A plan/seed/arm/brief rules | cap_0054.ac01 (k-minus-1, seed-repeat, other-arm, unregistered-brief; C:51) | brief named (C:66-68) | none |
| FR-003 | A:121-122, A:129-131 | cap_0054.ac01 (repairs-1, model-differs, mock, not-bench) | - | **low: an effort-only difference is not planted (model-differs covers the shared rule)** |
| FR-004 | A budget rules | cap_0054.ac01 (sum-off, registered-differs, over-cap, rounding-ok) | - | none |
| FR-005 | A:123-128 (sent, transport spy, verdict) | cap_0054.ac01 (sent-1 plants wire_sends 1 with sent 0; verdict-refused) | - | none |
| FR-009 | A exit 0/7/3/2 | cap_0054.ac01 (C:85 exit 2, C:90 exit 3) | - | none |
| FR-006 | A:186-210 | cap_0054.ac01 checks exactly one reason per fixture | "arm registration accepted: 6 briefs x 10 plans, worst ..., cap 12" checked (C:96) | **low: no fixture with two faults, so "list every failed rule" is untested** |
| FR-007 | A reads two files | cap_0054.ac01 source scan (C:111) and inputs byte-identical | - | none |
| FR-008 | planted fixtures only | cap_0054.ac01 | - | none |
| SC-001..SC-004 | as above | cap_0054.ac01 (Passed) | - | none |

T012 (plan Results) is still open in tasks.md. Money: the check is the guard for a paid arm D registration; it is a
standalone command (spec scope), the paid tool does not call it itself; no money gap inside this spec. Privacy/lost work: none.
