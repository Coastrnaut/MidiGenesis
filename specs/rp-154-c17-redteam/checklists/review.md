# Review Checklist: RP-154 Red team C17 (requirements quality)

**Purpose**: Unit tests for the requirements of the C17 red-team review (blindness, preregistration, logging, screening,
verification, audit, verdict)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that work is
done. Defaults (no interaction): depth Standard, audience author/reviewer, focus blindness + evidence verification.

## Requirement Completeness

- [x] CHK001 - Are the blind inputs enumerated field by field, so that reading any other C17 field is identifiably out of bounds? [Completeness, Spec §Blind inputs, FR-001] (Met: Blind inputs section lists the C17.json fields and scope.md; FR-001)
- [x] CHK002 - Is a negation stated for every reason (R1..R4) and at claim level before queries are run? [Completeness, Spec §Negations] (Met: Negations section: N1-N4 and claim level, written before search)
- [x] CHK003 - Does each reason have >= 8 preregistered queries including failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002] (Met: 9 queries per reason; new Clarification records the query-type coverage (null-result and survey terms in R1 only) as a preregistration limitation)
- [x] CHK004 - Are the Phase 2 inputs (C17.json, review files, argument node, counterarguments section) listed completely? [Completeness, FR-007] (Met: FR-007 now lists every C17 review file plus C17.json, the node and counterarguments.md)
- [x] CHK005 - Are all output fields of the brief schema named, including audit sub-fields and must_answer? [Completeness, Spec §Key Entities, contracts/redteam-output.md] (Met: Key Entities, data-model.md ReasonResult and RedTeamReport (audit sub-fields, must_answer); contract item 1)

## Requirement Clarity

- [x] CHK006 - Is "direct" defined unambiguously for a music claim, including how LLM text-planning studies are labelled? [Clarity, Spec §Clarifications] (Met: directness Clarification and FR-005: symbolic music or music generation; text-planning studies direct=false, music_domain=false)
- [x] CHK007 - Is stance defined relative to both original and revised reason text? [Clarity, Spec §Clarifications] (Met: stance Clarification: against both, bearing says which)
- [x] CHK008 - Is "top hits" defined (source ranking, count per source)? [Clarity, Spec §Clarifications, Assumptions] (Met: screening Clarification (Crossref top 20, DataCite top 15) and Assumptions (source relevance ranking))
- [x] CHK009 - Are verdict values and their meaning (stands/narrow/concede/drop) fixed? [Clarity, FR-008, SC-004] (Met: new verdict Clarification defines stands, narrow, concede and drop and what each carries)

## Requirement Consistency

- [x] CHK010 - Do the screening depths in the clarifications, the preregistration source note and plan Scale/Scope agree? [Consistency, Spec §Clarifications, plan.md] (Met: Clarification, preregistration source note and plan all say Crossref 20 plus DataCite 15; plan now records the delivered 719)
- [x] CHK011 - Is the base-rate counting rule (once per reason, irrelevant counted only in screened) consistent with the data model's uniqueness rule? [Consistency, Spec §Assumptions, data-model.md] (Met: Assumptions now match data-model uniqueness (work_key, reason) and the irrelevant count)

## Acceptance Criteria Quality

- [x] CHK012 - Is the minimum verified opposing evidence per reason quantified, with the rule for when the corpus has fewer? [Measurability, SC-003] (Met: SC-003: at least 2 per reason or an explicit none-found statement; screening Clarification forbids padding)
- [x] CHK013 - Is the quote-length limit stated as an objective check (< 15 words)? [Measurability, SC-005] (Met: SC-005 and contract item 4: fewer than 15 words)
- [x] CHK014 - Can the match between JSON base rates and the CSV be objectively checked? [Measurability, contracts/redteam-output.md] (Met: contract item 3; new base_rate Clarification (checked: counts equal the CSV))

## Scenario and Edge Case Coverage

- [x] CHK015 - Is the fallback specified when OpenAlex is out of budget, including the ban on adding funds? [Edge Case, Spec §Edge Cases] (Met: Edge Cases and FR-009: Crossref plus DataCite, source per call, never add funds)
- [x] CHK016 - Is handling defined for an on-topic work without open-access full text? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: listed in screening, not as verified evidence)
- [x] CHK017 - Is the treatment of post hoc (non-preregistered) queries specified so they cannot pass as preregistered? [Gap, contracts/redteam-output.md] (Met: FR-003 now requires the supplementary flag; contract item 2)
- [x] CHK018 - Is handling defined for preprint vs version-of-record identity conflicts? [Edge Case, Spec §Edge Cases] (Met: Edge Cases: both ids, version of record preferred)

## Non-Functional (security, provenance, write-set)

- [x] CHK019 - Is the write-set restricted explicitly, with git writes and other-file edits forbidden? [Security, FR-009] (Met: FR-009 write set; no git writes)
- [x] CHK020 - Are key-handling rules (bearer header only, never logged) and banned sources (Semantic Scholar, arXiv API, paywall bypass) stated? [Security, FR-009] (Met: FR-009 and plan Constraints: bearer header only, never logged; no Semantic Scholar, arXiv API or paywall bypass)

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
