# Per-role Configuration Requirements Quality Checklist: MG-479

**Purpose**: Unit tests for the requirements of MG-479 (capability validation, consent, no default surprise, privacy, durability, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Depth: standard; audience: lead reviewer (autonomous defaults, no interactive answers).

## Requirement Completeness

- [ ] CHK001 - Are all configurable fields (provider, model, request budget, token budget, tools) listed with ranges? [Completeness, Spec §FR-001]
- [ ] CHK002 - Is every capability rule (role exists, offline-only roles, profile present, model match, tools availability, budget ranges) specified? [Completeness, Spec §FR-002]
- [ ] CHK003 - Is the content of the durable record (version, author, reason, consent record, time) specified? [Completeness, Spec §FR-001]
- [ ] CHK004 - Is the apply step's selection of tasks (reassignable states, different provider) and its report defined? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 - Is "model" defined as part of the chosen provider profile rather than a free field? [Clarity, Spec §Assumptions]
- [ ] CHK006 - Is the consent decision delegated to the existing rule with its loopback setting? [Clarity, Spec §FR-003, §Clarifications]
- [ ] CHK007 - Are the scope statements the preview must show listed? [Clarity, Spec §FR-006]

## Requirement Consistency

- [ ] CHK008 - Is the relation to the per-user routing table stated without contradiction (never changed)? [Consistency, Spec §FR-005, §Clarifications]
- [ ] CHK009 - Are reassignable states consistent with the MG-360 reassignment rules? [Consistency, Spec §FR-007]
- [ ] CHK010 - Is offline treatment (budget 0, tools off) consistent across spec and data model? [Consistency, Spec §Edge Cases, data-model.md]

## Acceptance Criteria Quality

- [ ] CHK011 - Can "no global default override surprise" be measured objectively (identical routing data, other roles, tasks)? [Measurability, Spec §SC-003]
- [ ] CHK012 - Can "explicit consent" be verified as zero stored configurations without confirmation? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK013 - Are stale saves, read-only workspaces, agent and system actors addressed? [Coverage, Spec §Edge Cases, §FR-004]
- [ ] CHK014 - Is a stored configuration naming a profile missing on this computer handled without substitution? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is partial failure during apply (some tasks reassigned) described and reported? [Recovery, plan.md Complexity Tracking]

## Non-Functional: Privacy, Network, Locks, Accessibility

- [ ] CHK016 - Is it explicit that no credential, key, e-mail or path is stored? [Privacy, Spec §FR-001]
- [ ] CHK017 - Is it explicit that saving and applying contact no provider and write no song version (lock and revision invariants untouched)? [Coverage, Spec §SC-004, §NFR-001]
- [ ] CHK018 - Are keyboard access and text cues required for the panel? [Accessibility, Spec §FR-008]

## Dependencies, Assumptions, Evidence

- [ ] CHK019 - Is the dependency on MG-483/484/486/360/361 documented, and the relation to the unmerged MG-461 handoff and MG-494 switch noted? [Dependency, Gap]
- [ ] CHK020 - Is the limitation that the per-task request budget is recorded for runners (not enforced by an existing dispatcher) documented honestly? [Assumption, Spec §Assumptions]
- [ ] CHK021 - Are regression runs (routing, profiles, assignment, consent tests) and evidence logs listed? [Traceability, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. CHK019 and CHK020 are answered in tasks.md and
  the evidence README.
