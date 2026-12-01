# Agent Handoff Requirements Quality Checklist: MG-473

**Purpose**: Reviewer audit of the MG-473 requirements (input versions, outputs, stored edges and traces, stale labels, no hidden reasoning, regression, revision invariants, network, privacy, keyboard access, evidence)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement quality satisfied; it does not mean the implementation is done. Generated items are left unchecked; `/speckit-implement` reads them but never changes the markers.

## Requirement Completeness

- [x] CHK001 - Are all per-task input fields (base version, sequence, head status, role, provider, assignment version) listed? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the hand-off history defined as every assignment version with actor, reason and time? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK003 - Are all output kinds (candidates with decisions, result outcomes, approved versions) enumerated? [Completeness, Spec §FR-003]
- [x] CHK004 - Are both edge directions (prerequisites, dependents) and both traces required? [Completeness, Spec §FR-004, §FR-005]

## Requirement Clarity

- [x] CHK005 - Is "stale" distinguished from "behind the branch" with the source of each? [Clarity, Spec §Clarifications, §FR-006]
- [x] CHK006 - Is the decision of a candidate defined (newest patch decision naming its record)? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the trace ordering (plan order, excluding the task itself) specified? [Clarity, Contract]

## Requirement Consistency

- [x] CHK008 - Is the summary label consistent with MG-455 (heading and disclaimer)? [Consistency, Spec §FR-007]
- [x] CHK009 - Do stale semantics match MG-364 (final tasks never labelled)? [Consistency, Spec §Clarifications]

## Acceptance Criteria Quality

- [x] CHK010 - Can "trace the actual graph" be verified against stored dependency rows? [Measurability, Spec §SC-002]
- [x] CHK011 - Are forbidden reasoning phrases listed concretely? [Measurability, Spec §SC-003, Contract]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are empty outputs, reassigned tasks, damaged records and unknown sessions covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 - Is the unknown-task trace refusal specified? [Coverage, Contract]
- [x] CHK014 - Is read-only behaviour specified? [Coverage, Spec §Edge Cases]

## Non-Functional Requirements

- [x] CHK015 - Are "stores nothing", "no network" and "no Qt in core" stated? [Spec §NFR-001]
- [x] CHK016 - Is it stated that transcripts and raw responses are never read? [Privacy, Spec §FR-007]
- [x] CHK017 - Is the performance target quantified? [Clarity, Spec §NFR-002]
- [x] CHK018 - Are keyboard access, spoken names and non-colour stale markers required? [Coverage, Spec §FR-009]

## Dependencies, Invariants and Evidence

- [x] CHK019 - Is it stated that the view never changes assignments, revisions, branch heads or decisions? [Spec §Dependency, §Non-goals]
- [x] CHK020 - Are prior regressions identified (sessions, assignment, candidates, invalidation, guided decisions)? [Dependency, Plan §Testing]
- [x] CHK021 - Is the MG-468 seam documented as a divergence note? [Dependency, Plan §Divergence note]
- [x] CHK022 - Is the expected evidence identified (red phase, targeted Release and core-only runs, mock labelling)? [Traceability, Plan §Testing]

## Notes

- 22 items, all unchecked for the lead's review.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; in-memory reopen only (SQLite reopen not exercised); session runner does not yet record critic reports automatically; MG-476 CHK017 closed by FR-007
