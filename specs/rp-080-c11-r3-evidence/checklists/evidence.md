# Evidence Requirements Quality Checklist: Evidence C11-R3 (RP-080)

**Purpose**: Unit tests for the requirements of the C11-R3 evidence task (latency wording, labels, empty candidate
set, CoIn reassignment, write scope)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

Ownership: reviewer-owned. `[x]` means the reviewer judged the requirement well written, not that the work is done.
Defaults (autonomous): depth standard, audience integration lead / independent re-reviewer. `/speckit-implement`
reads checklist state but does not modify markers.

## Requirement Completeness
- [ ] CHK001 - Are requirements defined for what the note must say about cost (per-call records needed) and latency (descriptive only)? [Completeness, Spec §FR-002]
- [ ] CHK002 - Is the logging of the empty candidate set (folders checked, RP tag) specified? [Completeness, Spec §FR-004]
- [ ] CHK003 - Are the fields required on the reassigned CoIn item listed (`target_reason_original`, `music_domain`, `merged_from`)? [Completeness, Spec §FR-005a]

## Requirement Clarity
- [ ] CHK004 - Is "no latency claim attributed to a counted link" phrased so a reviewer can decide it from the note text alone? [Clarity, Spec §SC-001]
- [ ] CHK005 - Is the condition for changing versus keeping the note (CoIn merged or not) unambiguous? [Clarity, Spec §Clarifications]
- [ ] CHK006 - Is "review label" defined (which review file or matrix column wins)? [Clarity, Spec §FR-003]

## Requirement Consistency
- [ ] CHK007 - Is CoIn's placement consistent with RP-079's spec and its merge contract (verified once, placed once)? [Consistency, Spec §Clarifications]
- [ ] CHK008 - Does the unchanged reason text ("cost and latency records expose tradeoffs") conflict with the note's "latency descriptive" wording, and is the conflict acknowledged? [Conflict, Spec §Clarifications]
- [ ] CHK009 - Is the PDF cache location reconciled with the ledger acceptance text? [Conflict, Spec §Clarifications]

## Acceptance Criteria Quality
- [ ] CHK010 - Are SC-001..SC-004 objectively measurable from the three lit files? [Measurability, Spec §SC-001..SC-004]
- [ ] CHK011 - Is the end state "implemented, awaiting re-review" the acceptance outcome? [Acceptance Criteria, Spec §FR-006]

## Scenario & Edge Case Coverage
- [ ] CHK012 - Are requirements defined for a scout file appearing before Phase B and for CoIn failing verification? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 - Is it specified what happens if a counted link's cached PDF hash no longer matches? [Gap, contracts/reason-check.md]
- [ ] CHK014 - Is the latency evidence gap recorded somewhere the lead will see it? [Coverage, Spec §Clarifications]

## Non-Functional / Constraints
- [ ] CHK015 - Is the write scope (three lit files; no git writes; feature.json untouched) stated? [Constraint, Spec §FR-005]
- [ ] CHK016 - Is the dependency on RP-079 finishing first (CoIn) stated as an ordering requirement? [Dependency, plan.md]

## Notes
- Items are left unchecked for the reviewer.
