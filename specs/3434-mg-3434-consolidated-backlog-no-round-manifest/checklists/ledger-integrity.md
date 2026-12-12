# Ledger Integrity Requirements Checklist: One consolidated backlog

**Purpose**: Requirements-quality review of MG-3434 (ledger and tooling integrity)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

`[x]` means the reviewer judged the requirement text satisfies the item; it does not mean the work is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 - Are all files that allocate may write named, and is every other file excluded explicitly? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the fields, types and rules of the new backlog block fully specified? [Completeness, Spec §FR-002, data-model.md]
- [ ] CHK003 - Is the exact content of the cut Round 8 manifest (ids, counts, which records) specified? [Completeness, Spec §FR-004]
- [ ] CHK004 - Are the generated pages that must be rewritten listed? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is the Round 8 boundary stated as one id, with its source (owner decision / AC-2)? [Clarity, Spec §FR-005, Assumptions]
- [ ] CHK006 - Is the declared-total rule stated as a formula rather than prose? [Clarity, Spec §FR-003, data-model.md]
- [ ] CHK007 - Is the README wording the check requires ("<count> backlog", "287 Round 8") stated exactly? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK008 - Do the spec, contract and clarifications agree on the removal of `--manifest`? [Consistency, Spec §FR-010, contracts/allocate.md]
- [ ] CHK009 - Is the backlog count (2,148) consistent with the ledger total and the Round 8 count (1,280 + 2,148 = 3,428)? [Consistency, Assumptions]
- [ ] CHK010 - Do FR-001 and the clarification on backlog.md agree on who writes the backlog page? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [ ] CHK011 - Is each success criterion checkable by a named test or a byte comparison? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK012 - Does a requirement name the test that fails when a round manifest changes on allocate? [Traceability, Spec §FR-009]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are the behaviours for a ledger with no backlog block and with a malformed one both specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the refusal behaviour (nothing written) specified for every new failure mode? [Exception Flow, Spec §Edge Cases, contract]
- [ ] CHK015 - Is preservation of the historical Round 4-6 manifests and of the existing ledger records stated? [Coverage, Spec §FR-006, Assumptions]

## Notes

- Reviewer: the feature agent (lead brief), before `/speckit-analyze` (CLAUDE.md checklist rule).
