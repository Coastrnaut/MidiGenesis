# Provider-Safety Requirements Checklist: MG-1155 provider capability fingerprint

**Purpose**: Unit tests for the requirements on the fingerprint definition, pre-send refusal, no silent drop or switch, secrets and records
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item, not that the work is done.

## Requirement Completeness

- [x] CHK001 - Is the exact list of capability facts in the fingerprint input enumerated, rather than given by example? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the canonical form (key order, whitespace, encoding, value forms) fully specified? [Completeness, Spec §FR-008]
- [x] CHK003 - Are the refusal reason codes named for unsupported, unknown and changed? [Gap, Spec §FR-004, FR-009]
- [x] CHK004 - Are the request settings that are checked before send enumerated? [Completeness, Spec §FR-004]
- [x] CHK005 - Is the record field name and its placement in audit and run records specified, including the offline provider? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 - Is "unknown" defined as a recorded value distinct from false? [Clarity, Spec §Edge Cases, Clarifications]
- [x] CHK007 - Is it clear that only settings a request asks for can cause a refusal? [Clarity, Clarifications]
- [x] CHK008 - Is "a change of the fact list raises the version" stated with the new version string form? [Clarity, Spec §FR-008]

## Requirement Consistency

- [x] CHK009 - Is the test's use of a transport spy consistent with the feature's predecessor list (MG-1031 only; spy from MG-1078)? [Consistency, Dependency]
- [x] CHK010 - Do FR-004 (no silent drop, no switch) and FR-009 (no automatic resend) agree with the CLAUDE.md provider rules? [Consistency, Spec §FR-004, FR-009]
- [x] CHK011 - Is the audit record field-list change consistent with the rule to version historical fixture changes explicitly? [Consistency, Gap]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 measurable from the test output without judgement? [Measurability, Spec §SC-001..004]
- [x] CHK013 - Is SC-003 (GEN census unchanged) stated with what happens while MG-1145 has not landed? [Acceptance Criteria, Spec §FR-006]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are partial metadata of local models and metadata ordering differences addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the run behaviour after a "capability changed" stop (no resend, new run needed) stated? [Recovery, Spec §FR-009]

## Non-Functional and Safety

- [x] CHK016 - Is "no provider call to learn facts" stated, and is consent unchanged? [Non-Functional, Spec §Assumptions]
- [x] CHK017 - Is the secret rule for the fingerprint input stated with its check (MG-1031 scanner)? [Security, Spec §FR-005]
- [x] CHK018 - Is the test limited to mock metadata and a spy (no provider contacted, no key read)? [Security, Spec §FR-007, Edge Cases]
