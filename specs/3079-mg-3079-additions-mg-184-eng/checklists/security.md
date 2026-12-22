# Security and Offline Requirements Checklist: Offline probe listener rule (MG-3079)

**Purpose**: Review the quality of the listener-rule requirements before implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is "listener" defined for both TCP (listening state) and UDP (bound socket)? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is it stated which addresses the rule covers (all, loopback included)? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is the allowed case (a loopback client connection) stated explicitly? [Completeness, Spec §FR-002]
- [ ] CHK004 - Are the programs whose sockets count (the whole watched process tree) defined? [Completeness, Spec §Clarifications]
- [ ] CHK005 - Is the scope of the smoke change limited to the MCP step, with the reason given? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK006 - Are the pass and fail conditions of the new mode stated case by case (exchange, planted, contrast, client)? [Clarity, Spec §FR-005]
- [ ] CHK007 - Is the test name fixed (`backlog.r_idea_23204.ac01`) and the platform it is registered on stated? [Clarity, Spec §FR-005, §Assumptions]
- [ ] CHK008 - Is the report change (a `deny_listeners` key only when the rule is on) specified? [Clarity, Spec §FR-003]

## Requirement Consistency

- [ ] CHK009 - Is the rule consistent with MG-184 FR-001 (stdio only, no listener)? [Consistency, Spec §Input]
- [ ] CHK010 - Do FR-002 and the edge case on loopback client connections agree? [Consistency, Spec §FR-002, §Edge Cases]
- [ ] CHK011 - Do spec, plan and contract name the same four cases of the new mode? [Consistency, Spec §FR-005]

## Acceptance Criteria Quality

- [ ] CHK012 - Is the planted contrast (flagged with the rule, clean without) measurable as counts? [Measurability, Spec §SC-002]
- [ ] CHK013 - Is "existing probe tests keep passing" tied to named tests? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Is the unreadable-connection-table case required to fail, never to pass? [Coverage, Spec §Edge Cases]
- [ ] CHK015 - Is behaviour without the rule required to stay as before (no report change)? [Coverage, Spec §FR-007]

## Non-Functional (Security, Offline)

- [ ] CHK016 - Is it required that every test socket is loopback and nothing reaches the network? [Security, Spec §Assumptions]
- [ ] CHK017 - Is it stated that no real provider, key or model is involved? [Security, Gap]
- [ ] CHK018 - Is a planted fault (the rule ignored) named whose detection proves the test? [Security, Spec §User Story 1]

## Notes

- `/speckit-implement` reads these markers and does not change them.
