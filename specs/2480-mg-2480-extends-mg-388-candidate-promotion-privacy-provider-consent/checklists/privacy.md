# Privacy and Correctness Checklist: MG-2480

**Purpose**: Requirements-quality review of the shared-field preview and the kept conflict reasons
**Created**: 2026-12-21

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Is every kind of data a row may name listed, with when it appears? [Completeness, Spec §Clarifications]
- [x] CHK002 - Is it stated that rows come from the request content, never from a fixed list or the policy alone? [Completeness, Spec §FR-001]
- [x] CHK003 - Are the refusal report's kept items (kind, identity, reason, incoming, ancestor, target, candidate) named? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK004 - Is "exactly" in FR-005 defined by named parts of the two requests? [Clarity, Spec §FR-005]
- [x] CHK005 - Is "only as counts" for withheld material defined so that no note content appears? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK006 - Are User Story 1 scenario 2 and FR-005 consistent after the plan-time correction? [Consistency]
- [x] CHK007 - Is "request bytes unchanged" (FR-008) consistent with adding a preview? [Consistency, Spec §FR-008]

## Acceptance Criteria Quality

- [x] CHK008 - Are SC-001..SC-004 countable? [Measurability]
- [x] CHK009 - Is the planted hand-written list defined so it fails a named test? [Measurability, Spec §SC-003]

## Privacy Coverage

- [x] CHK010 - Is the private-region-with-shared-title case specified with its expected rows? [Coverage, Spec §US1 AC3]
- [x] CHK011 - Is a private selected track covered? [Edge Case, Spec §Edge Cases]
- [x] CHK012 - Is the wider-context opt-in covered as summaries only? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Is the open point (answered-conflict reasons in the stored decision) recorded rather than silently dropped? [Scope, Spec §Clarifications]
