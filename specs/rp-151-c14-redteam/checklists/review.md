# Review Checklist: RP-151 Red team C14

**Purpose**: Requirements-quality review of the red-team spec (blind ordering, preregistration, logging, screening,
verification, audit completeness, output format)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean work is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are the blind inputs enumerated exactly, so that any other C14 file read before Phase 2 is a violation? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section and FR-001)
- [x] CHK002 Is a negation stated for every reason R1..R4 and for the claim level? [Completeness, Spec §Negations] (Met: Negations N1-N4 and claim level)
- [x] CHK003 Does every reason have >= 8 preregistered queries including failure, null/limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason; term-type coverage rule and its gaps recorded (checklist-review Clarification))
- [x] CHK004 Are all audit fields (missed contrary, cherry-picking, overstated links, directness, base rate) required per reason? [Completeness, FR-007] (Met: FR-007 and Key Entities reason audit)

## Requirement Clarity

- [x] CHK005 Is "top hits" defined (source ranking, 20 per query) including the OpenAlex-exhausted fallback? [Clarity, Spec §Clarifications] (Met: Clarification 3 and Assumptions: 20 hits by source relevance, Crossref fallback)
- [x] CHK006 Is stance judged against the reason text rather than the claim, with an example per stance? [Clarity, Spec §Clarifications] (Met: Clarification 2 examples for opposes, supports, mixed; irrelevant defined in checklist review)
- [x] CHK007 Is "direct" defined separately for music-conflict evidence and for selection-mechanism evidence? [Clarity, FR-005] (Met: FR-005 defines direct for music claims and for mechanism claims)
- [x] CHK008 Is "unknown values" for R4 defined concretely enough to judge relevance? [Clarity, Spec §Clarifications] (Met: Clarification 4)

## Requirement Consistency

- [x] CHK009 Do the search-log fields in FR-003, data-model.md and the contract agree (including `source` values)? [Consistency] (Met: FR-003 now lists all logged fields and sources and governs data-model/contract)
- [x] CHK010 Do the base-rate counts required in FR-006 match the CSV columns defined in FR-004? [Consistency] (Met: FR-006 counts derive from the FR-004 stance column (delivered counts match the CSV))

## Acceptance Criteria Quality

- [x] CHK011 Are SC-001..SC-005 each objectively checkable from the three output files? [Measurability, Spec §Success Criteria] (Met: each SC maps to a field or count in the three outputs)
- [x] CHK012 Is the quote-length limit stated as a countable rule (< 15 words)? [Measurability, SC-005] (Met: SC-005 and FR-005: under 15 words)

## Edge Case Coverage

- [x] CHK013 Are fewer-than-15-hit queries, duplicates, missing OA full text and metadata conflicts addressed? [Edge Case, Spec §Edge Cases] (Met: Edge Cases)
- [x] CHK014 Is behaviour defined when no opposing evidence is found for a reason? [Edge Case, SC-003] (Met: SC-003: explicit statement in opposing_argument)

## Non-Functional / Constraints

- [x] CHK015 Are the write-set, no-git, key-handling, no-arXiv-API and no-paid-API constraints stated? [Security, FR-009] (Met: FR-009)
- [x] CHK016 Is never adding OpenAlex funds stated explicitly? [Gap, Spec §Edge Cases] (Met: Edge Cases: never add funds)

## Notes

- Items are reviewer-owned; generated unchecked.
