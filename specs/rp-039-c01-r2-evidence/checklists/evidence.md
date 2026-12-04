# Evidence Requirements Quality Checklist: Evidence C01-R2 (RP-039)

**Purpose**: Unit tests for the requirements of the C01-R2 evidence task (verification, merge rules, argument note
with design-property labelling, counterevidence, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [x] CHK001 - Are identity, hash and locator checks all required before Grammar-Aligned Decoding is merged? [Completeness, Spec §FR-002] (met: FR-002 and contracts/merge-record.md items 1-3)
- [x] CHK002 - Is the preserved field set (including `bearing`, `rebuttal_hint`, `target_reason`) and the added `revision`/`merged_from` specified? [Completeness, Spec §FR-003] (met: FR-003; data-model.md keeps all candidate fields (shape of rp-038 data-model, which lists bearing, rebuttal_hint, target_reason) plus revision, merged_from)
- [x] CHK003 - Is the content of the argument note fully specified (entailment, strongest counterevidence, cost-side items)? [Completeness, Spec §FR-006, research.md D4] (met: FR-006 and research.md D4 sentence plan including the cost-side items)

## Requirement Clarity
- [x] CHK004 - Is "design property of this system" defined precisely enough that a reviewer can tell it apart from a literature claim in the note? [Clarity, Spec §FR-011] (met: FR-011 now defines the term (product behaviour sourced from MidiGenesis code/docs, no citation, introduced as this system's design))
- [x] CHK005 - Is the ranking "ChatMusician 99.6% is strongest, cost-side items follow" justified by a stated rule? [Clarity, Spec §Clarifications] (met: Clarification 3 states the rule: would defeat the prevention half if true and is closest to music)
- [x] CHK006 - Is the reason's "removes whole classes of such errors" scope (code/SQL evidence, not music) stated where the note uses it? [Clarity, Spec §Context] (met: US1 Why and research.md D4 sentence 2 scope the prevention half to code/SQL decoding work)

## Requirement Consistency
- [x] CHK007 - Is the decision not to change the reason text consistent with adding a contrary item that limits it? [Consistency, Spec §Clarifications] (met: Clarification 1: the paper confirms the reason's wording; the cost goes to contrary and the note)
- [x] CHK008 - Is ChatMusician's presence in both lists consistent with the duplicate rule (same list only)? [Consistency, Spec §Edge Cases, §Clarifications] (met: Clarification 4, Edge Cases and FR-004 (same-list duplicate check))
- [x] CHK009 - Are write targets consistent across FR-008, plan and quickstart? [Consistency] (met: FR-008, plan Storage and quickstart step 5 agree)

## Acceptance Criteria Quality
- [x] CHK010 - Can SC-003 (named works are counted or merged) be judged objectively given four contrary items? [Measurability, Spec §SC-003] (met: SC-003 compares named works against the C01-R2 link and contrary lists)
- [x] CHK011 - Is "implemented, awaiting re-review" the defined end state? [Acceptance Criteria, Spec §FR-009] (met: FR-009)

## Scenario & Edge Case Coverage
- [x] CHK012 - Are requirements defined for the case where the 4-sentence limit cannot hold both the cost-side concession and the design clause (which one yields)? [Edge Case, research.md D4] (met: Clarification added (checklist review): the design clause yields, concessions stay)
- [x] CHK013 - Are hash mismatch, unreadable locator and concurrent edits of `lit/C01.json` addressed? [Coverage, Spec §Edge Cases] (met: Edge Cases cover hash mismatch, unreadable locator, concurrent edits (re-read after proceed))

## Non-Functional / Constraints
- [x] CHK014 - Are access and privacy constraints (open access, key as header only, quotes < 15 words) stated? [Non-Functional, Spec §FR-010] (met: FR-010 now states open access, no paywall bypass, key as header only, quotes < 15 words)
- [x] CHK015 - Is the prohibition on claiming that typed output improves musical quality stated as a requirement rather than only a scenario? [Gap, Spec §US2] (met: FR-012 added)

## Notes
- Items are left unchecked for the reviewer.
