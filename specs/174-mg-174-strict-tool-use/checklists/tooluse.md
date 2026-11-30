# Tool Use Requirements Quality Checklist: MG-174 Strict tool use

**Purpose**: Reviewer-owned unit tests for the MG-174 requirements (multi-turn loop, unknown-tool refusal, input validation, bounds, stop reasons, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the lead reviewer judged the requirements-quality criterion satisfied; it does not mean implementation is complete. Generated unchecked (autonomous run; depth Standard; audience: lead reviewer at gate).

## Requirement Completeness

- [x] CHK001 - Are the conversation validity rules (roles, exact one-to-one call/result pairing, immediate adjacency) fully specified? [Completeness, Spec §FR-001]
- [x] CHK002 - Is every documented stop reason assigned an explicit outcome, including unknown future values? [Completeness, Spec §FR-007]
- [x] CHK003 - Are the local definition checks (names, handlers, subset, 20 strict tools, 24 optional, 16 union) all listed with their source? [Completeness, Spec §FR-003, research.md]
- [x] CHK004 - Is the content of the loop result (transcript, usage, events) defined well enough for audit (MG-180) to consume later? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK005 - Is "unknown tool refusal" defined precisely: which handlers run (none of the turn), how the loop ends and what is logged? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK006 - Are per-call versus whole-turn failures distinguished unambiguously? [Clarity, Clarifications]
- [x] CHK007 - Are all numeric bounds (calls per loop, calls per turn, invalid inputs, result size) stated with defaults and ranges? [Clarity, Spec §FR-006, §FR-008]
- [x] CHK008 - Is the correlation id format and uniqueness scope stated? [Clarity, Spec §FR-009, Clarifications]

## Requirement Consistency

- [x] CHK009 - Is the unknown-tool decision consistent with the documented strict-mode guarantee and the documented is_error pattern? [Consistency, research.md R1]
- [x] CHK010 - Is pause_turn handling consistent with the documented "add no user message" rule and with the conversation validity rules? [Consistency, Spec §FR-007, §FR-001]
- [x] CHK011 - Are the structured-output schema limits shared consistently with MG-173 when both features are used in one request? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK012 - Are the multi-turn and unknown-tool acceptance criteria stated as exact call and handler counts? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK013 - Is the wire-shape criterion observable from raw request bodies independent of the adapter code? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are reused/empty ids, too many calls per turn, handler failures and providers without tool support covered? [Coverage, Spec Edge Cases]
- [x] CHK015 - Are provider failures in the middle of a loop (after some tools ran) addressed, including what is reported about already executed tools? [Coverage, Exception Flow]
- [x] CHK016 - Is the treatment of tool results as untrusted content (indirect prompt injection) addressed or explicitly deferred? [Security, Gap, research.md]

## Non-Functional (Security, Offline, Cost)

- [x] CHK017 - Is it required that no tool runs with unvalidated input, even when the provider claims strict mode? [Security, Spec §FR-004]
- [x] CHK018 - Is bounded spend (provider calls per loop) tied to the later budget feature (MG-176)? [Cost, Spec Assumptions]
- [x] CHK019 - Is the core loop required to stay Qt- and network-free with the single existing transport? [Constraint, plan.md]

## Dependencies, Evidence and Regression

- [x] CHK020 - Are historical suites affected by the contract change (`ChatTurn`) named in the gate? [Regression, plan.md Migration]
- [x] CHK021 - Is the boundary with the MCP/tool registry owner (MG-183+) and approvals (MG-194/196) stated? [Dependency, Spec Assumptions]
- [x] CHK022 - Is the threat register update (T06) tied to named tests? [Traceability, plan.md Summary]

## Notes

- Items are evaluated by the lead reviewer; `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked the offline default with no built-in model id (a test scans src/ and include/), secure migration that never leaves key-like values in settings, the workspace-id pattern guarding header injection, schema-subset refusal before any provider call, unknown-tool refusal running no handler of that turn, and streaming off by default with no partial score commit; all tests use 127.0.0.1 mocks and fake keys, real provider validation stays MG-181.
