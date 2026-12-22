# Security Requirements Quality Checklist: MG-1329 key-ring connect and secret sweep

**Purpose**: Unit tests for the requirements on key handling, the pinned model and the secret sweep
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Is the only permitted key source for a key-ring connect stated, including when a key file also exists? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is the behaviour for a missing key under the chosen label specified, including the absence of every fallback? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the behaviour for a malformed or invalid stored label specified? [Gap]
- [ ] CHK004 - Are the sweep's skip reasons enumerated, and is every skip required to be counted and named? [Completeness, Spec §FR-009]

## Requirement Clarity

- [ ] CHK005 - Is "served model" defined, and is the comparison with the pin exact rather than by alias or prefix? [Clarity, Spec §Assumptions, §FR-003]
- [ ] CHK006 - Is "holdout-safe" defined by a concrete rule (which paths are dropped, and when relative to opening files)? [Clarity, Spec §FR-008]
- [ ] CHK007 - Are the sweep's results and their exit outcomes, including precedence when both apply, stated? [Clarity, Spec §FR-009]

## Requirement Consistency

- [ ] CHK008 - Are the stop-after-mismatch rule and the no-automatic-resend rule consistent with the edge case of a mismatch on the first reply? [Consistency, Spec §FR-004, §Edge Cases]
- [ ] CHK009 - Are the surfaces in scope consistent between the clarifications, the Assumptions split and the plan (no studio CLI Claude route)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [ ] CHK010 - Can "the key file is never read" be measured objectively (a count of reads)? [Measurability, Spec §SC-001]
- [ ] CHK011 - Is the sweep's count equality stated as an exact relation between listed, scanned, skipped and an independent count? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are a reply with no served model and a pin not listed by the provider both covered? [Coverage, Spec §User Story 1, §Edge Cases]
- [ ] CHK013 - Are links, file-name (not folder) holdout matches and binary-named files covered for the sweep? [Coverage, Spec §Edge Cases, §User Story 3]

## Non-Functional (privacy and data protection)

- [ ] CHK014 - Is it required that key text never appears in records, messages, logs or sweep findings? [Security, Spec §FR-005, §FR-010]
- [ ] CHK015 - Are the test-only rules (keys planted at run time and marked fake, zero outbound connections, mocks never real) stated? [Security, Spec §FR-010, §SC-006, §Assumptions]

## Dependencies and Assumptions

- [ ] CHK016 - Is backward compatibility of stored settings, ledgers, projects and audits stated, with the old route for a missing field? [Assumption, Spec §FR-011]
- [ ] CHK017 - Is the reliance on existing behaviour for AC-2 documented with the tests that prove it? [Dependency, Spec §Already on main]

## Notes

- Items are judged one by one against spec, plan and contracts.
