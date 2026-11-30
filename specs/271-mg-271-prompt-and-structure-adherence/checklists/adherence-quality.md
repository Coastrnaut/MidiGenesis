# Adherence Quality Checklist: MG-271 Prompt and structure adherence

**Purpose**: Unit tests for the requirements text of structure adherence evaluation.
**Created**: 2026-11-30
**Defaults (autonomous run)**: depth Standard; audience PR reviewer (lead); focus exact regions and hard/soft categories, plus offline, prompt-set and regression constraints.

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; not implementation status. `/speckit-implement` reads checklist state but does not modify markers.

## Requirement Completeness

- [x] CHK001 Is every constraint id listed with its hard/soft category? [Completeness, Spec §Clarifications]
- [x] CHK002 Are all region fields (section, bars, ticks, track, note identities) defined for each constraint kind? [Completeness, Spec §Clarifications, Data model]
- [x] CHK003 Are the conversions from song plan and compose request specified field by field? [Completeness, Spec §FR-004, §Clarifications]
- [x] CHK004 Are all invalid-request conditions enumerated with one error code? [Completeness, Spec §US3, §Clarifications]

## Requirement Clarity

- [x] CHK005 Is relative energy defined precisely (density, normalizer, tolerance, no-notes case)? [Clarity, Spec §Clarifications]
- [x] CHK006 Is the end bar convention (exclusive) stated and applied to section and note regions alike? [Clarity, Spec §Clarifications]
- [x] CHK007 Are declared and estimated keys distinguished, with the scale-family equivalence spelled out? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the section matching rule (by order) and the treatment of label differences explicit? [Clarity, Spec §Edge Cases]
- [x] CHK009 Is "motif return" limited to tagged notes, with the reason stated? [Clarity, Spec §Edge Cases, Research]

## Requirement Consistency

- [x] CHK010 Is the scoring rule consistent with MG-084 (hard 2, soft 1) and is MG-084 itself stated as unchanged? [Consistency, Spec §FR-003, §FR-007]
- [x] CHK011 Does "exactly one unsatisfied item per planted violation" reconcile with a key request producing two items? [Consistency, Spec §US1]
- [x] CHK012 Are hard/soft assignments consistent between spec Clarifications, data model and research worked fixture? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 Does the planted fixture define every expected unsatisfied item with its region and category so the outcome is checkable by hand? [Measurability, Research §Worked fixture]
- [x] CHK014 Is "no hard violation for a composed piece" bounded to the constraints derivable from the compose request? [Measurability, Spec §SC-002]
- [x] CHK015 Is oracle independence and the oracle's fixed request defined? [Measurability, Spec §FR-006, Contract]

## Scenario and Edge Case Coverage

- [x] CHK016 Are missing sections, extra composition sections, sections without notes and pieces without any notes covered? [Coverage, Spec §US3, §Clarifications]
- [x] CHK017 Are drums excluded from pitch-class exclusions and is this consistent with role exclusions (which do include drums)? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Is the behaviour for multiple key changes within one section defined (last change at or before the start bar)? [Edge Case, Spec §Clarifications]

## Non-Functional, Provenance and Constraints

- [x] CHK019 Is it explicit that no prompt text is parsed and no evaluation prompt set is read, keeping the protocol check unaffected? [Constraint, Spec §Assumptions, Research]
- [x] CHK020 Is read-only behaviour (locks and composition unchanged) required? [Constraint, Spec §FR-005]
- [x] CHK021 Are offline / no-network / no-model constraints stated? [Constraint, Spec §Assumptions]
- [x] CHK022 Is a performance expectation stated? [Non-Functional, Plan §Technical Context]

## Regression and Evidence

- [x] CHK023 Are baseline byte-identity, registry count and MG-084 behaviour tied to named gates? [Regression, Spec §FR-007, §SC-003]
- [x] CHK024 Are evidence locations (red phase, gate logs with counts) specified? [Evidence, Gap]

## Notes

- Generated autonomously; all items left unchecked for the lead reviewer.

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, research and docs/metrics/round2-families.md; spot checks of the no-legal-determination wording (MG-270), dBFS-not-loudness limits (MG-269), unchanged composition under localization (MG-272) and holdout isolation (no source/test reference to P031-P040; governance.protocol clean); all items confirmed.
