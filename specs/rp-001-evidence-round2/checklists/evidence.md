# Evidence Requirements Quality Checklist: Evidence round 2 (RP-WP1)

**Purpose**: Unit tests for the requirements of the evidence package (verification, directness, argument notes,
counterevidence, honesty, access/privacy)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults: depth standard, audience author (integration lead).

## Requirement Completeness
- [ ] CHK001 - Are identity-check fields (title, authors, year, venue as resolved) required for every new link? [Completeness, Spec §FR-003]
- [ ] CHK002 - Is the content of an argument note (joint entailment, strongest counterevidence) fully specified? [Completeness, Spec §FR-006]
- [ ] CHK003 - Are requirements defined for links already counted that a re-reviewer flags? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Is "method of the study" required as part of each link record, per the owner's "source and method" rule? [Completeness, Spec §FR-005]

## Requirement Clarity
- [ ] CHK005 - Is "direct" defined so two reviewers would classify the same study identically? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "where one exists" made testable by a concrete search-trail threshold? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is "representative" evidence defined (e.g. not only cherry-picked positive results)? [Ambiguity, Gap]
- [ ] CHK008 - Is the boundary between "narrowed" and "replaced" reasons defined? [Clarity, Spec §Edge Cases]

## Requirement Consistency
- [ ] CHK009 - Is the per-reason target (3) consistent with the owner's "2-3 sources per reason" definition? [Consistency, Spec §Context, §Clarifications]
- [ ] CHK010 - Do SC-001/SC-002 targets align with the honesty rule that shortfalls are reported, not padded? [Consistency, Spec §SC-001, §Assumptions]
- [ ] CHK011 - Is the "integration lead alone edits master artifacts" rule consistent with the renderer change for argument notes? [Consistency, Spec §FR-009, §FR-010]

## Acceptance Criteria Quality
- [ ] CHK012 - Can SC-003 ("argument note names counterevidence") be judged objectively? [Measurability, Spec §SC-003]
- [ ] CHK013 - Is each ledger task's acceptance traceable to FR-001..FR-008? [Traceability, Spec §FR-013]

## Scenario and Edge Case Coverage
- [ ] CHK014 - Are requirements defined for a re-review that lowers a reason below 2 links? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is handling of preprint/published duplicates across different reasons (not only within one) specified? [Coverage, Gap]
- [ ] CHK016 - Is the outcome for C04-R4 if no study exists stated (blocked vs narrowed)? [Coverage, Spec §US1]

## Non-Functional (Access, Privacy, Honesty)
- [ ] CHK017 - Are lawful-access limits (no paywall bypass, OA only) stated as requirements, not assumptions? [Coverage, Spec §FR-004, §FR-011]
- [ ] CHK018 - Is the prohibition on personal data in queries and logs specified? [Completeness, Spec §FR-011]
- [ ] CHK019 - Are quote-length and paraphrase limits specified for copyright safety? [Completeness, Spec §FR-005]
- [ ] CHK020 - Is the exclusion of repository experiments as literature explicit? [Clarity, Spec §FR-012]

## Dependencies & Assumptions
- [ ] CHK021 - Is the dependency on workers running in the shared checkout documented with a hand-over point? [Dependency, Spec §Assumptions]
- [ ] CHK022 - Are external access limits (OpenAlex quota, Semantic Scholar blocked, arXiv pacing) documented as assumptions? [Assumption, Spec §Assumptions]

## Notes
- `/speckit-implement` reads checklist state but does not modify markers.
