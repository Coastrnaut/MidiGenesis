# Review Checklist: RP-154 Red team C17 (requirements quality)

**Purpose**: Unit tests for the requirements of the C17 red-team review (blindness, preregistration, logging, screening,
verification, audit, verdict)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned; `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that work is
done. Defaults (no interaction): depth Standard, audience author/reviewer, focus blindness + evidence verification.

## Requirement Completeness

- [ ] CHK001 - Are the blind inputs enumerated field by field, so that reading any other C17 field is identifiably out of bounds? [Completeness, Spec §Blind inputs, FR-001]
- [ ] CHK002 - Is a negation stated for every reason (R1..R4) and at claim level before queries are run? [Completeness, Spec §Negations]
- [ ] CHK003 - Does each reason have >= 8 preregistered queries including failure, null-result, limitation, survey and neutral terms? [Completeness, Spec §Preregistered queries, FR-002]
- [ ] CHK004 - Are the Phase 2 inputs (C17.json, review files, argument node, counterarguments section) listed completely? [Completeness, FR-007]
- [ ] CHK005 - Are all output fields of the brief schema named, including audit sub-fields and must_answer? [Completeness, Spec §Key Entities, contracts/redteam-output.md]

## Requirement Clarity

- [ ] CHK006 - Is "direct" defined unambiguously for a music claim, including how LLM text-planning studies are labelled? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is stance defined relative to both original and revised reason text? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is "top hits" defined (source ranking, count per source)? [Clarity, Spec §Clarifications, Assumptions]
- [ ] CHK009 - Are verdict values and their meaning (stands/narrow/concede/drop) fixed? [Clarity, FR-008, SC-004]

## Requirement Consistency

- [ ] CHK010 - Do the screening depths in the clarifications, the preregistration source note and plan Scale/Scope agree? [Consistency, Spec §Clarifications, plan.md]
- [ ] CHK011 - Is the base-rate counting rule (once per reason, irrelevant counted only in screened) consistent with the data model's uniqueness rule? [Consistency, Spec §Assumptions, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK012 - Is the minimum verified opposing evidence per reason quantified, with the rule for when the corpus has fewer? [Measurability, SC-003]
- [ ] CHK013 - Is the quote-length limit stated as an objective check (< 15 words)? [Measurability, SC-005]
- [ ] CHK014 - Can the match between JSON base rates and the CSV be objectively checked? [Measurability, contracts/redteam-output.md]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Is the fallback specified when OpenAlex is out of budget, including the ban on adding funds? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is handling defined for an on-topic work without open-access full text? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the treatment of post hoc (non-preregistered) queries specified so they cannot pass as preregistered? [Gap, contracts/redteam-output.md]
- [ ] CHK018 - Is handling defined for preprint vs version-of-record identity conflicts? [Edge Case, Spec §Edge Cases]

## Non-Functional (security, provenance, write-set)

- [ ] CHK019 - Is the write-set restricted explicitly, with git writes and other-file edits forbidden? [Security, FR-009]
- [ ] CHK020 - Are key-handling rules (bearer header only, never logged) and banned sources (Semantic Scholar, arXiv API, paywall bypass) stated? [Security, FR-009]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
