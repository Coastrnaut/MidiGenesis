# Review Checklist: RP-151 Red team C14

**Purpose**: Requirements-quality review of the red-team spec (blind ordering, preregistration, logging, screening,
verification, audit completeness, output format)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean work is done.
`/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [ ] CHK001 Are the blind inputs enumerated exactly, so that any other C14 file read before Phase 2 is a violation? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 Is a negation stated for every reason R1..R4 and for the claim level? [Completeness, Spec §Negations]
- [ ] CHK003 Does every reason have >= 8 preregistered queries including failure, null/limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 Are all audit fields (missed contrary, cherry-picking, overstated links, directness, base rate) required per reason? [Completeness, FR-007]

## Requirement Clarity

- [ ] CHK005 Is "top hits" defined (source ranking, 20 per query) including the OpenAlex-exhausted fallback? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is stance judged against the reason text rather than the claim, with an example per stance? [Clarity, Spec §Clarifications]
- [ ] CHK007 Is "direct" defined separately for music-conflict evidence and for selection-mechanism evidence? [Clarity, FR-005]
- [ ] CHK008 Is "unknown values" for R4 defined concretely enough to judge relevance? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 Do the search-log fields in FR-003, data-model.md and the contract agree (including `source` values)? [Consistency]
- [ ] CHK010 Do the base-rate counts required in FR-006 match the CSV columns defined in FR-004? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-005 each objectively checkable from the three output files? [Measurability, Spec §Success Criteria]
- [ ] CHK012 Is the quote-length limit stated as a countable rule (< 15 words)? [Measurability, SC-005]

## Edge Case Coverage

- [ ] CHK013 Are fewer-than-15-hit queries, duplicates, missing OA full text and metadata conflicts addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is behaviour defined when no opposing evidence is found for a reason? [Edge Case, SC-003]

## Non-Functional / Constraints

- [ ] CHK015 Are the write-set, no-git, key-handling, no-arXiv-API and no-paid-API constraints stated? [Security, FR-009]
- [ ] CHK016 Is never adding OpenAlex funds stated explicitly? [Gap, Spec §Edge Cases]

## Notes

- Items are reviewer-owned; generated unchecked.
