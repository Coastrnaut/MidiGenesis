# Audit Requirements Quality Checklist: RP-168

**Purpose**: Validate that the RP-168 requirements define a traceable, bounded, privacy-safe audit
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion met; `/speckit-implement` reads but does
not change these markers.

## Requirement Completeness

- [x] CHK001 - Is the audited commit required to be named in full, with its retrieval method? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the exact set of mismatch items to re-check enumerated? [Completeness, Spec §Clarifications]
- [x] CHK003 - Are all five fields of a finding required? [Completeness, Spec §FR-003]
- [x] CHK004 - Are all seven search areas named and required to be reported as covered? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Are the three severity levels defined with a decision rule? [Clarity, Spec §Assumptions]
- [x] CHK006 - Are the three item states (fixed, partly fixed, open) defined, including the code-fixed-but-spec-stale case? [Clarity, Spec §Edge Cases]
- [x] CHK007 - Is "evidence" restricted to source on the audited commit, excluding local binaries? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is "top 10" ordering defined (paper-relevant first)? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Do the allowed output paths in FR-005 match the plan's structure? [Consistency, Spec §FR-005]
- [x] CHK010 - Is the item count in Assumptions consistent with the Clarifications list (17)? [Consistency]

## Acceptance Criteria Quality

- [x] CHK011 - Are SC-001..SC-004 countable without judgement? [Measurability, Spec §Success Criteria]
- [x] CHK012 - Does each user story have Given/When/Then scenarios and an independent test? [Acceptance Criteria]

## Scenario and Edge Case Coverage

- [x] CHK013 - Is the case of origin/main moving during the audit addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the "pinned build" qualifier case in the paper addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional (privacy, network, scope)

- [x] CHK015 - Is network access limited to `git fetch` and provider calls excluded? [Security, Spec §FR-006]
- [x] CHK016 - Is editing of product code, scripts, tests and the mismatch list excluded? [Scope, Spec §FR-005]
- [x] CHK017 - Is the lead named as the one who merges findings into the mismatch list? [Dependency, Spec §Assumptions]

## Notes

- Product-facing names (paths, `git show`) are evidence formats, not implementation details.
