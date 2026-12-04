# Evidence Requirements Quality Checklist: Evidence C16-R2 (RP-099)

**Purpose**: Unit tests for the requirements of the C16-R2 evidence task (verification, verdict rule, no-direct
closure, argument note, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are all three verification checks (identity, cached-PDF hash, locator read) required before the Makris 2022 merge? [Completeness, Spec §FR-002] (Met: FR-002, US1 scenarios 1-2)
- [x] CHK002 - Are the fields to preserve and add on merge (`revision`, `merged_from`, `music_domain`, verdict) specified? [Completeness, Spec §FR-003, §FR-013] (Met: FR-003 and FR-013)
- [x] CHK003 - Is the content of a no-direct closure (one-line string, query count, source count, log tag) fully specified? [Completeness, Spec §FR-008] (Met: FR-008: one-line string, >=6 queries, >=2 named sources, RP-099 tag (FR-007))
- [x] CHK004 - Are the argument note's required contents and the treatment of the two partial links specified? [Completeness, Spec §FR-006, §US2] (Met: FR-006; US2 Independent Test labels partial links)
- [x] CHK005 - Is the requirement to record a proposed rewording (instead of editing the reason text) specified with a location? [Completeness, Spec §FR-011, §FR-014] (Met: FR-011 and FR-014 (feature directory; research.md wording_log proposal))

## Requirement Clarity
- [x] CHK006 - Is the verdict rule (supports only if a measure relates generated drums to the conditioning tracks) stated precisely enough that two reviewers reach the same verdict? [Clarity, Spec §FR-013] (Met: FR-013 and Clarifications)
- [x] CHK007 - Is it clear which condition triggers the closure search (dropped, partial or indirect) and which does not (direct supporting merge)? [Clarity, Spec §Clarifications] (Met: Clarifications no-direct closure Q)
- [x] CHK008 - Is "the 2019 Makris paper is a different work" stated so the duplicate rule is not misapplied? [Clarity, Spec §US1 scenario 3] (Met: US1 scenario 3)
- [x] CHK009 - Is the read version (arXiv preprint) vs identity record (Springer chapter) rule unambiguous? [Clarity, Spec §Edge Cases] (Met: Edge Cases first two bullets)

## Requirement Consistency
- [x] CHK010 - Is SC-002's two-branch outcome consistent with FR-001 and FR-008? [Consistency, Spec §SC-002] (Met: SC-002 branches match FR-001 and FR-008)
- [x] CHK011 - Is the PDF cache location (`docs/pdf/`) consistent with the umbrella and ledger wording, or is the difference explained? [Consistency, Spec §Clarifications] (Met: Clarifications: docs/pdf/ primary, out/paper-cache legacy)
- [x] CHK012 - Is the "no symbolic evidence" clause handling consistent between FR-011, the claim text and the note requirement? [Consistency, Spec §FR-011] (Met: FR-011 freezes both texts; note may only report pending evidence (US2 scenario 1))

## Acceptance Criteria Quality
- [x] CHK013 - Can SC-003 (every named work labelled counted, partial or merged) be judged objectively? [Measurability, Spec §SC-003] (Met: SC-003 labels counted, partial or merged)
- [x] CHK014 - Is the closure report format ("counted 2 + merged pending M") defined well enough to be checked? [Measurability, Spec §FR-010] (Met: FR-010)

## Scenario and Edge Case Coverage
- [x] CHK015 - Are requirements defined for a merged-direct link that later fails re-review (reopened closure search)? [Coverage, Spec §Clarifications] (Met: Clarifications: a rejected re-review reopens the closure search)
- [x] CHK016 - Are requirements defined for preprint/published table differences and hash mismatches? [Edge Case, Spec §Edge Cases] (Met: Edge Cases bullets 1-2; hash mismatch in umbrella and plan)
- [x] CHK017 - Is the concurrent-edit risk on `lit/C16.json` addressed? [Coverage, Spec §Edge Cases] (Met: Edge Cases last bullet)

## Dependencies and Assumptions
- [x] CHK018 - Is the OpenAlex search budget (<= 60 per worker) and the 2-source requirement reflected in the closure requirement? [Dependency, Gap] (Met: FR-008 now names the sources and the 60-search OpenAlex budget from plan.md)
- [x] CHK019 - Is the listening result of Makris 2022 constrained to that system (no MidiGenesis quality claim)? [Assumption, Gap] (Met: new FR-016 (listening results stay with the cited system))

## Notes
- Items are left unchecked for the independent reviewer.
