# Evidence Requirements Quality Checklist: Evidence round 2 (RP-WP1)

**Purpose**: Unit tests for the requirements of the evidence package (verification, directness, argument notes,
counterevidence, honesty, access/privacy)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults: depth standard, audience author (integration lead).

## Requirement Completeness
- [x] CHK001 - Are identity-check fields (title, authors, year, venue as resolved) required for every new link? [Completeness, Spec §FR-003] (Met: FR-003 names title, authors, year and venue as resolved via Crossref, DataCite or arXiv)
- [x] CHK002 - Is the content of an argument note (joint entailment, strongest counterevidence) fully specified? [Completeness, Spec §FR-006] (Met: FR-006 and User Story 2: joint entailment plus strongest counterevidence answered or conceded, at most 4 sentences when first written)
- [x] CHK003 - Are requirements defined for links already counted that a re-reviewer flags? [Completeness, Spec §Clarifications] (Met: Clarifications (only new or flagged links re-reviewed) and FR-008 (a flagged link counts only after re-review))
- [x] CHK004 - Is "method of the study" required as part of each link record, per the owner's "source and method" rule? [Completeness, Spec §FR-005] (Met: FR-005 requires "study context and method" on each new link)

## Requirement Clarity
- [x] CHK005 - Is "direct" defined so two reviewers would classify the same study identically? [Clarity, Spec §FR-002] (Met: Clarification "What makes a link direct?" (symbolic music or LLM-driven music generation; other domains indirect); per-claim rules recorded in directness_note)
- [x] CHK006 - Is "where one exists" made testable by a concrete search-trail threshold? [Clarity, Spec §FR-002] (Met: Clarification: at least 6 logged queries across 2 or more sources before closing without a direct link (FR-002))
- [x] CHK007 - Is "representative" evidence defined (e.g. not only cherry-picked positive results)? [Ambiguity, Gap] (Met: FR-014 defines representative evidence (contrary and null results sought and reported))
- [x] CHK008 - Is the boundary between "narrowed" and "replaced" reasons defined? [Clarity, Spec §Edge Cases] (Met: after Clarification "Checklist review 2026-12-03" (narrowed keeps the mechanism, replaced changes the premise))

## Requirement Consistency
- [x] CHK009 - Is the per-reason target (3) consistent with the owner's "2-3 sources per reason" definition? [Consistency, Spec §Context, §Clarifications] (Met: Clarification "Is 3 a cap?": 3 is the target, 2-3 the floor range)
- [x] CHK010 - Do SC-001/SC-002 targets align with the honesty rule that shortfalls are reported, not padded? [Consistency, Spec §SC-001, §Assumptions] (Met: Assumptions: targets are aims, shortfalls reported, never padded; SC-002 requires a trail for each remaining reason)
- [x] CHK011 - Is the "integration lead alone edits master artifacts" rule consistent with the renderer change for argument notes? [Consistency, Spec §FR-009, §FR-010] (Met: FR-009/FR-010 reserve master artifacts and tools/integrate.py (renderer) for the lead; workers write per-claim files only)

## Acceptance Criteria Quality
- [x] CHK012 - Can SC-003 ("argument note names counterevidence") be judged objectively? [Measurability, Spec §SC-003] (Met: SC-003 is a yes/no test: the note names a counterevidence item or says "none found after search")
- [x] CHK013 - Is each ledger task's acceptance traceable to FR-001..FR-008? [Traceability, Spec §FR-013] (Met: FR-013 plus ledger acceptance texts that restate FR-001..FR-006 per RP task (verified on RP-052, RP-054))

## Scenario and Edge Case Coverage
- [x] CHK014 - Are requirements defined for a re-review that lowers a reason below 2 links? [Edge Case, Spec §Edge Cases] (Met: after Clarification "Checklist review 2026-12-03" (reason reopens; never closes as supported below 2))
- [x] CHK015 - Is handling of preprint/published duplicates across different reasons (not only within one) specified? [Coverage, Gap] (Met: after Clarification "Checklist review 2026-12-03" (counts once per reason; reused works listed))
- [x] CHK016 - Is the outcome for C04-R4 if no study exists stated (blocked vs narrowed)? [Coverage, Spec §US1] (Met: User Story 1 scenario 3: stays blocked or is narrowed/replaced with the original kept)

## Non-Functional (Access, Privacy, Honesty)
- [x] CHK017 - Are lawful-access limits (no paywall bypass, OA only) stated as requirements, not assumptions? [Coverage, Spec §FR-004, §FR-011] (Met: FR-004 (lawful open-access full text) and FR-011 (no paywall bypass) are requirements)
- [x] CHK018 - Is the prohibition on personal data in queries and logs specified? [Completeness, Spec §FR-011] (Met: FR-011 forbids personal data for the whole package, queries and logs included; WORKER-BRIEF access rules repeat it)
- [x] CHK019 - Are quote-length and paraphrase limits specified for copyright safety? [Completeness, Spec §FR-005] (Met: FR-005: paraphrase at most 2 sentences, quotes under 15 words)
- [x] CHK020 - Is the exclusion of repository experiments as literature explicit? [Clarity, Spec §FR-012] (Met: FR-012 states repository experiments never count as literature)

## Dependencies & Assumptions
- [x] CHK021 - Is the dependency on workers running in the shared checkout documented with a hand-over point? [Dependency, Spec §Assumptions] (Met: after Clarification "Checklist review 2026-12-03" (research worktree; hand-over by per-claim files and report))
- [x] CHK022 - Are external access limits (OpenAlex quota, Semantic Scholar blocked, arXiv pacing) documented as assumptions? [Assumption, Spec §Assumptions] (Met: Assumptions plus Clarification "Checklist review 2026-12-03" (OpenAlex bearer-only, no keyless fallback; Semantic Scholar blocked; arXiv 3 s))

## Notes
- `/speckit-implement` reads checklist state but does not modify markers.
