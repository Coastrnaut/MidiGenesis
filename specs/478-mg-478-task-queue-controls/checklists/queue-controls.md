# Task Queue Controls Requirements Quality Checklist: MG-478

**Purpose**: Unit tests for the requirements of MG-478 (dependency rules, durability, human control, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied, not that code is done.
Depth: standard; audience: lead reviewer (autonomous defaults, no interactive answers).

## Requirement Completeness

- [ ] CHK001 - Is "hard prerequisite" defined in terms of the existing readiness rule, and is it stated that no soft links exist? [Completeness, Spec §Clarifications, §Assumptions]
- [ ] CHK002 - Are the task states eligible for move, retry and skip each listed explicitly? [Completeness, Spec §FR-002, §FR-004, §FR-005]
- [ ] CHK003 - Is the durable record of every control (positions + event, or lifecycle transition) specified? [Completeness, Spec §FR-003, §FR-004]
- [ ] CHK004 - Are the reasons shown for unavailable controls required for every control? [Completeness, Spec §FR-001, §FR-008]

## Requirement Clarity

- [ ] CHK005 - Is "independent" defined (no dependency path in either direction) for the reorder rule? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "unfinished dependent" defined (transitive; not succeeded and not cancelled)? [Clarity, Spec §FR-004]
- [ ] CHK007 - Is the queue version a change must match defined precisely? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Is the skip reason text format specified? [Clarity, Spec §FR-004]

## Requirement Consistency

- [ ] CHK009 - Are the retry rules consistent with the MG-357 lifecycle actors (user-only retry, resume, retry_uncertain)? [Consistency, Spec §FR-005]
- [ ] CHK010 - Is skip-as-cancel consistent with the lifecycle (cancel is final) and with history display? [Consistency, Spec §Assumptions]
- [ ] CHK011 - Are session status rules (paused, interrupted, completed, cancelled) consistent across move, skip and retry? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Can "cannot skip hard prerequisites" be verified against an oracle independent of the implementation? [Measurability, Spec §SC-001]
- [ ] CHK013 - Is "changes durable" measurable through reopen and readiness order? [Measurability, Spec §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are stale-version, read-only, agent and system refusals all required to store nothing? [Coverage, Spec §FR-006, §SC-003]
- [ ] CHK015 - Are boundary moves (first, last) and moves past non-pending tasks addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 - Is a damaged session's behaviour specified? [Edge Case, Spec §Edge Cases]
- [ ] CHK017 - Is the uncertain-outcome retry acknowledgement wording and absence behaviour specified? [Coverage, Spec §US3, §Clarifications]

## Non-Functional: Network, Locks, Revisions, Accessibility, Privacy

- [ ] CHK018 - Is it explicit that no control sends a request, starts a task, changes assignments or writes a song version (lock and revision invariants untouched)? [Coverage, Spec §FR-007, §SC-004]
- [ ] CHK019 - Are keyboard shortcuts specified for every control and state expressed in words? [Accessibility, Spec §FR-008]
- [ ] CHK020 - Is the performance target quantified? [Measurability, Spec §NFR-002]
- [ ] CHK021 - Is it stated that event payloads hold ids, keys and positions only (no prompt text or credentials)? [Privacy, data-model.md]

## Dependencies, Assumptions, Evidence

- [ ] CHK022 - Is the relation to MG-459 session controls and MG-460 next action (branch not yet merged) documented as non-blocking? [Dependency, Gap]
- [ ] CHK023 - Are regression expectations (session service, lifecycle, approval inbox) and evidence logs documented? [Traceability, plan.md]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers. CHK022 is answered in tasks.md
  (divergence note: MG-459/MG-460 on another branch; this feature uses only MG-357..359 services on main).
