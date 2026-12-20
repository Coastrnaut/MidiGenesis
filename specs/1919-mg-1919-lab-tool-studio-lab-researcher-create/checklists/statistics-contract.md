# Statistics Contract Checklist: Rank-biserial in `studio stats paired`

**Purpose**: Requirements-quality review of the output contract, zero handling, Pratt naming, oracle independence and captures
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer found the requirement quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Is the formula stated with the exact set of differences it ranges over (non-zero only) and the tie rule (mid-ranks)? [Completeness, Spec §FR-001]
- [ ] CHK002 Is the behaviour for every test (wilcoxon, sign, permutation) and every zero method specified? [Coverage, Spec §Clarifications]
- [ ] CHK003 Is the independent-oracle requirement specified with what it compares and a planted defect? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK004 Is "null with reason" tied to a named existing key and its exact texts for both empty and all-zero input? [Clarity, Spec §FR-003]
- [ ] CHK005 Is the Pratt key name and its exclusivity with `rank_biserial` stated without ambiguity? [Clarity, Spec §FR-002, §FR-003]
- [ ] CHK006 Is the "minimum n" part of the AC resolved with a stated, reversible decision rather than left open? [Ambiguity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Is the null-at-zero rule's difference from stats.py (which returns 0) documented consistently in spec and research? [Consistency, Spec §Assumptions]
- [ ] CHK008 Do the schema-version statement and the capture re-recording rule agree (optional key only, other keys unchanged)? [Consistency, Spec §FR-004, §SC-003]

## Acceptance Criteria Quality

- [ ] CHK009 Do the acceptance scenarios give hand-computed numbers (including ties and Pratt) that can be checked objectively? [Measurability, Spec §SC-001]
- [ ] CHK010 Is the parity tolerance quantified? [Measurability, Spec §User Story 3]

## Edge Cases and Constraints

- [ ] CHK011 Are clustered input, non-finite entries and Pratt above the exact limit addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK012 Is it stated that no locked CHART metric is affected (owner decision 325)? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state; it does not change markers.
