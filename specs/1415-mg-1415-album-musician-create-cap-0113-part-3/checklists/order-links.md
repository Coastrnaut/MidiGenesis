# Order Links Checklist: Album motif analysis across transposition and album order

**Purpose**: Unit tests for the requirements of the order-links option and the transposed-motif proof (reviewer, standard)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it is not implementation progress.

## Requirement Completeness

- [ ] CHK001 - Is the matching rule (interval pattern, any transposition, any chords) stated with its existing source? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the members of the link result (order, pairs, linked flag, count) listed for both orders? [Completeness, Spec §FR-002, data-model]
- [ ] CHK003 - Is the output location and schema id of the link result named? [Completeness, Spec §FR-004a]

## Requirement Clarity

- [ ] CHK004 - Is "linked" defined, including unmeasured songs and fragmented occurrences? [Clarity, Spec §FR-003]
- [ ] CHK005 - Is the shuffled order defined precisely enough to be reproduced (seed, method, draw limit, differs from the album order)? [Clarity, Spec §FR-004]
- [ ] CHK006 - Is "re-harmonised" defined? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [ ] CHK007 - Is the unchanged default output (FR-005) consistent with the map being identical with the option (Clarifications)? [Consistency]
- [ ] CHK008 - Is the distinction from the MG-1234 figure links stated so the two "link" reports are not confused? [Consistency, Spec §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK009 - Are SC-001..SC-004 countable (places found, pairs, links, byte identity)? [Measurability, Spec §SC]
- [ ] CHK010 - Does the ledger fail condition (absolute-pitch matching) map to a planted fault? [Traceability, Spec §FR-008]

## Edge Case Coverage

- [ ] CHK011 - Are one-track and two-track albums, unmeasured songs, unsearchable motifs and an empty bible covered? [Edge Case, Spec §Edge Cases]

## Non-Functional

- [ ] CHK012 - Are read-only, deterministic, offline, no spend and no metric registry row stated? [Spec §FR-006, §FR-007]
- [ ] CHK013 - Is the evidence (test name and pass line) named? [Traceability, Quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
