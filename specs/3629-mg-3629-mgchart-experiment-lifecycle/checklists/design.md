# Design Artifacts Requirements Quality Checklist: MG-3629

**Purpose**: Requirements quality of the backfilled design artifacts (research.md, data-model.md, contracts/lifecycle.md,
quickstart.md) against spec.md and amendments 001-003
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality met, not that the work is implemented.

## Requirement Completeness

- [x] CHK001 Are all workspace files (plan, run record, receipts, cancel, result, proposal, credit, metrics) documented with their write rule (once, atomic, append)? [Completeness, Spec FR-6, FR-10]
- [x] CHK002 Is the run state set of FR-10 and the per-step state set both enumerated in the data model? [Completeness, Spec FR-10]
- [x] CHK003 Does the contract list a code for every refusal the spec and amendment 001 name (stale plan, parent and receipt, lease, audibility, rules stamp, no credit, credit held, wall limit)? [Completeness, Spec FR-3, FR-11, FR-13, FR-17; Amendment 001]
- [x] CHK004 Are the shared catalogue records (title lease, credit) documented with their fields and their key? [Completeness, Spec FR-13; Amendment 001 A2]

## Requirement Clarity

- [x] CHK005 Is the rules-stamp rule stated exactly (configuration order, '+' components, superset passes)? [Clarity, Spec FR-17]
- [x] CHK006 Is it stated which records are free of timestamps and timings, so serial and parallel runs can be compared byte for byte? [Clarity, Spec FR-5, SC-1]
- [x] CHK007 Is "complete" for a title defined from records alone, independent of the exit code? [Clarity, Spec FR-12]

## Requirement Consistency

- [x] CHK008 Is the worker cap stated consistently (two, MG-3630 admission) and is the spec's "4 workers" in SC-1 explained? [Consistency, Spec SC-1, tasks.md notes]
- [x] CHK009 Are the proposal and credit boundary and the "never moves a pointer" rule stated the same in research and the contract? [Consistency, Spec FR-7]
- [x] CHK010 Is the routing of `midigenesis experiment` and MCP `chart.experiment` consistent with FR-1 and amendment 001's T009 disposition, with mg.experiment/1 plans unchanged? [Consistency, Spec FR-1]

## Acceptance Criteria Quality

- [x] CHK011 Does the quickstart name a test for each success criterion SC-1..SC-8? [Traceability, Spec SC-1..SC-8]
- [x] CHK012 Is it stated that the observations in tests and by hand are planted and offline? [Measurability, Spec FR-9]

## Scenario and Edge Case Coverage

- [x] CHK013 Are cancel, resume after a crash and resume after a changed receipt each covered by a stated behaviour? [Coverage, Spec Scenario 2, FR-6, FR-11]
- [x] CHK014 Is a missing observation defined (step failed, dependants unresolved, never a measured loss)? [Edge Case, Spec FR-14]
- [x] CHK015 Is the no-catalogue case (workspace-only credit, no lease) stated? [Edge Case, Amendment 001 A2]
- [x] CHK016 Is the 9A persistence across restarts tied to the MG-3609 title memory with the memory root recorded? [Coverage, Spec FR-16]

## Non-Functional Requirements and Dependencies

- [x] CHK017 Are offline, no-DAW-unless-declared and no-resend rules stated in the contract? [Non-functional, Spec FR-9]
- [x] CHK018 Are the dependencies MG-3605, MG-3609, MG-3626..MG-3628, MG-3630 and MG-3632 named where the artifacts rely on them? [Dependency, Spec Assumptions]
- [x] CHK019 Is the T007 move to MG-3696 reflected, so no artifact claims thin Python steps? [Consistency, Amendment 003]

## Notes

- Review 2026-12-18 (slot-4): all 19 items met. Three were fixed before ticking: CHK009 (the contract now says
  credit never moves a pointer), CHK015 (the data model states the no-catalogue case) and CHK018/CHK019 (research.md
  names the dependencies and that T007 moved to MG-3696).

- `/speckit-implement` reads checklist state but does not modify markers.
