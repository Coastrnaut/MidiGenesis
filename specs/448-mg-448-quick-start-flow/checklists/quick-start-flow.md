# Quick-start flow Checklist: MG-448 Quick-start flow

**Purpose**: Reviewer-owned requirements-quality review (workspace before generation, cancel preserves draft, offline default, provider and location choices, privacy, accessibility, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the work is
implemented. Generated unchecked (autonomous run, standard depth, audience: lead reviewer).

## Requirement Completeness

- [x] CHK001 - Are the wizard steps and their order fully enumerated with the actions available on each? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the exact moment the workspace is created defined (and what is created then)? [Completeness, Spec §Clarifications]
- [x] CHK003 - Is the content of the kept pre-creation draft enumerated? [Completeness, Spec §Key Entities]
- [x] CHK004 - Are requirements defined for what happens to the kept draft after a successful creation? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 - Is "before generation" defined as an observable ordering between creation, storing and the first request? [Clarity, Spec §FR-005]
- [x] CHK006 - Are the folder-name rules (replaced characters, reserved names, length) specific enough to build a table oracle? [Clarity, Spec §Clarifications]
- [x] CHK007 - Are "network share" and "synchronised folder" defined by concrete path patterns? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the difference between warnings (continue allowed) and blocking problems explicit? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK009 - Is the offline default consistent with the constitution's offline-default and no-silent-fallback rules? [Consistency, Spec §FR-002]
- [x] CHK010 - Does the brief step reuse the MG-447 brief limits and save-before-dispatch rule without redefining them? [Consistency, Spec §Dependency]
- [x] CHK011 - Is the provider reference format consistent with MG-483 profile references? [Consistency, Spec §FR-003]

## Acceptance Criteria Quality

- [x] CHK012 - Are SC-001..SC-004 objectively countable (files created, requests made, actions taken)? [Measurability, Spec §SC]
- [x] CHK013 - Is the 3-action first-song target stated with its starting point? [Clarity, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are cancel requirements defined for every step, before and after creation? [Coverage, Spec §US2]
- [x] CHK015 - Are failure requirements defined for workspace creation errors (permissions, disk full)? [Exception Flow, Spec §Edge Cases]
- [x] CHK016 - Are occupied-folder and existing-workspace targets addressed? [Edge Case, Spec §US3]
- [x] CHK017 - Is the behaviour for a missing previously chosen provider profile specified? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is recovery from a malformed kept draft specified? [Recovery, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK019 - Is "no outbound request during the wizard" stated so it can be checked with a request oracle? [Measurability, Spec §SC-004]
- [x] CHK020 - Are credential-exclusion requirements stated for both the kept draft and the stored provider choice? [Security, Spec §FR-008]
- [x] CHK021 - Are keyboard and accessible-name requirements defined for every wizard control? [Accessibility, Spec §FR-009]
- [x] CHK022 - Is it stated that nothing is ever deleted or overwritten by cancel or by an occupied target? [Durability, Spec §FR-006]

## Dependencies, Regression and Evidence

- [x] CHK023 - Are the unchanged existing flows (classic wizard, Simple page, opening a workspace) listed as regression scope? [Dependency, Spec §Dependency]
- [x] CHK024 - Is the shell "New song" entry identified as a seam owned by MG-402..406? [Assumption, Spec §Assumptions]
- [x] CHK025 - Is the `.mgworkspace` extension decision deferred to the compatibility ADR rather than assumed? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers. Items left unchecked for the lead reviewer.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; offline only; panels undocked pending the MG-466 journey gate placement
