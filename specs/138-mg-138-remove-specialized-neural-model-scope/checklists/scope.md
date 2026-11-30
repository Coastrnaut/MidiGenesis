# Scope Requirements Quality Checklist: MG-138 Remove specialized neural model scope

**Purpose**: Unit-test the requirements for removal completeness, legacy compatibility, history preservation and policy-check exclusions
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 Are all five removed models named explicitly, with every active surface they appear in (manifests, service layer, UI, tokenizer, docs) enumerated? [Completeness, Spec §FR-001..FR-003, FR-008]
- [x] CHK002 Are the components that must be retained (generic worker isolation, extension SDK, local LLM entry and gating) stated as requirements rather than only assumptions? [Completeness, Spec §Edge Cases]
- [x] CHK003 Is the content and location of the historical archive specified? [Completeness, Spec §Clarifications, FR-001]

## Requirement Clarity

- [x] CHK004 Is the exact legacy route reason text specified so it can be verified? [Clarity, Spec §FR-004]
- [x] CHK005 Is "active" code/docs defined precisely by inclusion and exclusion paths? [Clarity, Spec §FR-005]
- [x] CHK006 Is the list of forbidden terms, including tokenizer API names, defined? [Clarity, Spec §FR-005, SC-001]

## Requirement Consistency

- [x] CHK007 Are the historical-preservation requirement (FR-007) and the removal of round-1 tests (Clarifications) consistent with the constitution's evidence rules? [Consistency, Spec §FR-007]
- [x] CHK008 Is retaining a legacy "neural" engine marker consistent with "no active neural dependency"? [Consistency, Spec §Assumptions, FR-002]

## Acceptance Criteria Quality

- [x] CHK009 Can SC-001 (zero occurrences) be measured objectively given the allowlist? [Measurability, Spec §SC-001]
- [x] CHK010 Are pass/fail outcomes for legacy loading defined for both the with-fallback and no-fallback cases? [Measurability, Spec §SC-002, FR-004]

## Scenario and Edge Case Coverage

- [x] CHK011 Are requirements defined for a user-supplied manifest that still lists a removed model? [Edge Case, Spec §Edge Cases]
- [x] CHK012 Are requirements defined for saved projects (not just requests) that reference legacy engines? [Coverage, Spec §US2-2]

## Dependencies and Assumptions

- [x] CHK013 Is the dependency on the MG-137 baseline check documented as the proof of history preservation? [Dependency, Spec §FR-007, SC-003]
- [x] CHK014 Is the assumption that no training code exists stated and checkable? [Assumption, Spec §Assumptions]

## Notes

- Reviewer pass 2026-11-30 (autonomous, owner instruction "use best judgement"): CHK002 and CHK006 were gaps; spec amended with FR-009 (retained components) and FR-010 (forbidden terms). All 14 items now satisfied.
