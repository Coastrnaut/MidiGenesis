# Evidence Requirements Quality Checklist: Evidence C01-R2 (RP-039)

**Purpose**: Unit tests for the requirements of the C01-R2 evidence task (verification, merge rules, argument note
with design-property labelling, counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are identity, hash and locator checks all required before Grammar-Aligned Decoding is merged? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the preserved field set (including `bearing`, `rebuttal_hint`, `target_reason`) and the added `revision`/`merged_from` specified? [Completeness, Spec §FR-003]
- [ ] CHK003 - Is the content of the argument note fully specified (entailment, strongest counterevidence, cost-side items)? [Completeness, Spec §FR-006, research.md D4]

## Requirement Clarity
- [ ] CHK004 - Is "design property of this system" defined precisely enough that a reviewer can tell it apart from a literature claim in the note? [Clarity, Spec §FR-011]
- [ ] CHK005 - Is the ranking "ChatMusician 99.6% is strongest, cost-side items follow" justified by a stated rule? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is the reason's "removes whole classes of such errors" scope (code/SQL evidence, not music) stated where the note uses it? [Clarity, Spec §Context]

## Requirement Consistency
- [ ] CHK007 - Is the decision not to change the reason text consistent with adding a contrary item that limits it? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Is ChatMusician's presence in both lists consistent with the duplicate rule (same list only)? [Consistency, Spec §Edge Cases, §Clarifications]
- [ ] CHK009 - Are write targets consistent across FR-008, plan and quickstart? [Consistency]

## Acceptance Criteria Quality
- [ ] CHK010 - Can SC-003 (named works are counted or merged) be judged objectively given four contrary items? [Measurability, Spec §SC-003]
- [ ] CHK011 - Is "implemented, awaiting re-review" the defined end state? [Acceptance Criteria, Spec §FR-009]

## Scenario & Edge Case Coverage
- [ ] CHK012 - Are requirements defined for the case where the 4-sentence limit cannot hold both the cost-side concession and the design clause (which one yields)? [Edge Case, research.md D4]
- [ ] CHK013 - Are hash mismatch, unreadable locator and concurrent edits of `lit/C01.json` addressed? [Coverage, Spec §Edge Cases]

## Non-Functional / Constraints
- [ ] CHK014 - Are access and privacy constraints (open access, key as header only, quotes < 15 words) stated? [Non-Functional, Spec §FR-010]
- [ ] CHK015 - Is the prohibition on claiming that typed output improves musical quality stated as a requirement rather than only a scenario? [Gap, Spec §US2]

## Notes
- Items are left unchecked for the reviewer.
