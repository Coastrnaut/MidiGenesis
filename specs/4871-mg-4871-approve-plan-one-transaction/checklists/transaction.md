# Transaction Requirements Checklist: Approving a paid AI plan is one step

**Purpose**: Requirements-quality review of atomicity, no-send, recovery and person-visible texts for MG-4871
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text to meet the criterion. It does not mean the work is
done. Lead 2026-12-25: reopened; an outside judge ticks these items, not the feature agent.

## Requirement Completeness

- [x] CHK001 Are all records that make up one approval listed, so "all or none" has a defined scope? [Completeness, Spec §FR-001, data-model.md]
- [x] CHK002 Is the boundary between the approval step and the run (what is inside the one step and what is not) stated? [Completeness, Spec §FR-009, Clarifications]
- [x] CHK003 Are the CLI's approval and its repeated approval covered, not only the studio? [Completeness, Spec §FR-007]
- [x] CHK004 Is the read-only song folder case specified for both approval and "Start generation"? [Completeness, Spec §FR-006]

## Requirement Clarity

- [x] CHK005 Is "has no run" defined in observable terms? [Clarity, Spec §FR-009, Clarifications]
- [x] CHK006 Is "nothing is stored" unambiguous, covering every record of CHK001? [Clarity, Spec §FR-001]
- [x] CHK007 Are the person-visible failure and button texts given as exact drafts and marked owner wording? [Clarity, contracts/approve-plan.md]

## Requirement Consistency

- [x] CHK008 Do the spec's failure sentence (FR-002, SC-004) and the contract's draft text say the same thing (not approved, nothing stored or sent, approvable again)? [Consistency]
- [x] CHK009 Are the error codes before any write and the codes after a failed commit consistent with the "all or none" rule? [Consistency, contracts/approve-plan.md]

## Acceptance Criteria Quality

- [x] CHK010 Is atomicity measurable with a failure planted at each step, and approval repeated afterwards? [Measurability, Spec §SC-001, §FR-008]
- [x] CHK011 Is the no-send rule measurable as a count of provider requests? [Measurability, Spec §SC-002]
- [x] CHK012 Is "Start generation exactly once" measurable (two presses, one run)? [Measurability, Spec §SC-003]

## Scenario Coverage (exception and recovery)

- [x] CHK013 Is the program ending after the approval was stored but before the run started covered? [Recovery, Spec Edge Cases]
- [x] CHK014 Is the program ending during the approval write covered? [Recovery, Spec Edge Cases]
- [x] CHK015 Is "Start generation" pressed after a run started elsewhere covered? [Exception, Spec Edge Cases]
- [x] CHK016 Are older half-stored approvals explicitly in or out of scope? [Scope, Clarifications]

## Non-Functional, Privacy and Safety

- [x] CHK017 Do the requirements keep the run's existing consent, budget and no-automatic-resend rules, with no new send path? [Safety, Spec §FR-004]
- [x] CHK018 Is the Qt-free core constraint kept for the transaction work? [Constraint, plan.md Constitution Check]

## Dependencies and Assumptions

- [x] CHK019 Is the neighbour feature that changes the same planner (MG-4802) named, with the scope that avoids overlap? [Dependency, Spec Assumptions, plan.md Coordination]
- [x] CHK020 Is the assumption that the store supports several records in one transaction stated, and tied to an existing pattern? [Assumption, Spec Assumptions, research.md]

## Notes

- Ticked by hand on 2026-12-28 from the outside reader's report: C:/GIT/MidiGenesis-tmp/closeout/converge-lostwork-g14.md, "Third reading", (2).
- 2026-12-25: the feature agent's own read found CHK015 a gap and added a spec edge case and a contract text; the boxes stay open for the outside judge.
