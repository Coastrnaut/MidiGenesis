# Plan Editing Requirements Quality Checklist: MG-452

**Purpose**: Reviewer audit of the MG-452 requirements (validation and preview, reject and alternative, durability, human control, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked.

## Requirement Completeness

- [ ] CHK001 - Are all brief fields and their limits specified, including which are optional? [Completeness, Spec §FR-001, data-model.md]
- [ ] CHK002 - Are diagnostic codes, fields and severities defined for every validation rule? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the content of the preview (ranges, totals, estimate, graph, description) fully enumerated? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are the status transitions of a plan (draft, rejected, started, damaged) all defined? [Completeness, data-model.md]
- [ ] CHK005 - Are the requirements for what start records and returns specified? [Completeness, Spec §FR-008]

## Requirement Clarity

- [ ] CHK006 - Is "stale" defined precisely for saves, rejects and starts? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is the duration estimate formula stated and labelled as an estimate? [Clarity, Spec §Assumptions]
- [ ] CHK008 - Is the disabled-kind ordering rule unambiguous (transitive prerequisites)? [Clarity, Spec §FR-004]
- [ ] CHK009 - Is the 25% duration warning threshold defined relative to the estimate? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [ ] CHK010 - Is the full-kind preview graph required to equal the existing default song plan, keeping one plan authority? [Consistency, Spec §FR-004]
- [ ] CHK011 - Are person-only rules consistent with the guided/collaborative plan decisions that follow start? [Consistency, Spec §FR-009]
- [ ] CHK012 - Do the rejected-plan rules agree between FR-006 and the clarifications? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK013 - Can SC-001..SC-005 be measured by automated checks with hand-computed oracles? [Measurability, Spec §SC]
- [ ] CHK014 - Is NFR-001 tied to a measured test on a named reference host rather than a universal claim? [Measurability, Spec §NFR-001]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are concurrent edits of the same plan covered (stale refusal, nothing stored)? [Coverage, Spec §US2]
- [ ] CHK016 - Are read-only workspace behaviours specified for every operation? [Coverage, Spec §Edge Cases]
- [ ] CHK017 - Is the behaviour for damaged stored plan revisions specified? [Coverage, Spec §Edge Cases]
- [ ] CHK018 - Is the partial-failure case of start (session created, decision not recorded) specified with its user-visible outcome? [Recovery, Spec §Clarifications]
- [ ] CHK019 - Is reopening after save/reject/alternative/start required to show identical state? [Coverage, Spec §SC-003]

## Non-Functional Requirements

- [ ] CHK020 - Is "no network, provider or transcript access" stated for every operation including start? [Security, Spec §NFR-002, §SC-004]
- [ ] CHK021 - Are privacy limits on plan records (no credentials, paths, provider data) stated? [Privacy, Spec §NFR-003]
- [ ] CHK022 - Are keyboard operation and spoken names required for every control, with problems shown as text? [Accessibility, Spec §FR-012]
- [ ] CHK023 - Is "typing stores nothing" stated as a requirement with explicit write actions listed? [Human control, Spec §FR-011]

## Dependencies, Assumptions and Evidence

- [ ] CHK024 - Is the MG-447/MG-451 dependency and its reconciliation seam documented? [Dependency, plan.md divergence note]
- [ ] CHK025 - Are prior regressions (session creation, guided plan approval, default song plan) named as unaffected? [Regression, Gap]
- [ ] CHK026 - Is the evidence expected (red log, targeted tests, core-only build) identified? [Traceability, quickstart.md]

## Notes

- Agent review pass 2026-12-01: CHK025 gap resolved by adding the regression statement to spec Assumptions. Items left unchecked for the lead.
