# Security Requirements Quality Checklist: MG-1329 key-ring connect and secret sweep

**Purpose**: Unit tests for the requirements on key handling, the pinned model and the secret sweep
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 - Is the only permitted key source for a key-ring connect stated, including when a key file also exists? [Completeness, Spec §FR-001] (met: FR-001 and Story 1 scenario 2)
- [x] CHK002 - Is the behaviour for a missing key under the chosen label specified, including the absence of every fallback? [Completeness, Spec §FR-002] (met: FR-002 and Story 1 scenario 5)
- [x] CHK003 - Is the behaviour for a malformed or invalid stored label specified? [Gap] (met: FR-002 second sentence; contracts/key-ring-connect.md)
- [x] CHK004 - Are the sweep's skip reasons enumerated, and is every skip required to be counted and named? [Completeness, Spec §FR-009] (met: FR-009 (size_limit, unreadable) and contracts/secret-sweep.md)

## Requirement Clarity

- [x] CHK005 - Is "served model" defined, and is the comparison with the pin exact rather than by alias or prefix? [Clarity, Spec §Assumptions, §FR-003] (met: Assumptions (served model) and FR-003 exact match; Clarifications Q1)
- [x] CHK006 - Is "holdout-safe" defined by a concrete rule (which paths are dropped, and when relative to opening files)? [Clarity, Spec §FR-008] (met: FR-008 (any path containing holdout, any case, before any file is opened))
- [x] CHK007 - Are the sweep's results and their exit outcomes, including precedence when both apply, stated? [Clarity, Spec §FR-009] (met: FR-009 (clean 0, found 5, incomplete 3; found wins), the table every mg_evidence command uses)

## Requirement Consistency

- [x] CHK008 - Are the stop-after-mismatch rule and the no-automatic-resend rule consistent with the edge case of a mismatch on the first reply? [Consistency, Spec §FR-004, §Edge Cases] (met: FR-004 and Edge Cases (first reply refused before kept); no conflict)
- [x] CHK009 - Are the surfaces in scope consistent between the clarifications, the Assumptions split and the plan (no studio CLI Claude route)? [Consistency, Spec §Clarifications] (met: Clarifications Q5 as corrected at plan step; plan Summary surface correction)

## Acceptance Criteria Quality

- [x] CHK010 - Can "the key file is never read" be measured objectively (a count of reads)? [Measurability, Spec §SC-001] (met: SC-001 (0 reads of the key file))
- [x] CHK011 - Is the sweep's count equality stated as an exact relation between listed, scanned, skipped and an independent count? [Measurability, Spec §SC-003] (met: SC-003 and Story 3 scenario 1 (listed = scanned + skipped = independent count))

## Scenario and Edge Case Coverage

- [x] CHK012 - Are a reply with no served model and a pin not listed by the provider both covered? [Coverage, Spec §User Story 1, §Edge Cases] (met: FR-003 (own refusal code for a reply without a model) and Edge Cases (pin not listed))
- [x] CHK013 - Are links, file-name (not folder) holdout matches and binary-named files covered for the sweep? [Coverage, Spec §Edge Cases, §User Story 3] (met: Edge Cases (link, holdout in a file name) and Story 3 scenario 2 (binary-named))

## Non-Functional (privacy and data protection)

- [x] CHK014 - Is it required that key text never appears in records, messages, logs or sweep findings? [Security, Spec §FR-005, §FR-010] (met: FR-005 and FR-010)
- [x] CHK015 - Are the test-only rules (keys planted at run time and marked fake, zero outbound connections, mocks never real) stated? [Security, Spec §FR-010, §SC-006, §Assumptions] (met: FR-010, SC-006 and Assumptions (mocks))

## Dependencies and Assumptions

- [x] CHK016 - Is backward compatibility of stored settings, ledgers, projects and audits stated, with the old route for a missing field? [Assumption, Spec §FR-011] (met: FR-011)
- [x] CHK017 - Is the reliance on existing behaviour for AC-2 documented with the tests that prove it? [Dependency, Spec §Already on main] (met: Already on main paragraph and FR-006 (cli.studio_critique.local_qwen, cli.studio_critique_s5a_loopback))

## Notes

- Items are judged one by one against spec, plan and contracts.
