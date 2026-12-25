# Requirements Review Checklist: MG-2011 A rejected candidate cannot be promoted

**Purpose**: Unit tests for the requirements of the rejected-promotion guard
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 Are all promotion paths named, with an acceptance scenario each? [Completeness, Spec §FR-001, §Clarifications, §US1 scenarios 1-3]
- [x] CHK002 Is "rejected" defined as the current disposition (newest record wins), so reinstatement is covered? [Completeness, Spec §Key Entities, §FR-005]
- [x] CHK003 Is the refusal's code and message specified? [Completeness, Spec §Clarifications] (gate 4c review 2026-12-25: met, Clarifications and FR-001 give ws.promote.rejected and the message text)

## Requirement Clarity

- [x] CHK004 Is it clear which paths check inside the save and which (staging) only read? [Clarity, Spec §FR-002]
- [x] CHK005 Is it clear that inbox approval of task candidates is out of scope? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK006 Is the refusal order consistent with existing refusals for non-person callers? [Consistency, Spec §FR-004]
- [x] CHK007 Are "leaves main unchanged" and "stores nothing" stated consistently in FR and SC? [Consistency, Spec §FR-003, §SC-001]

## Scenario and Edge Coverage

- [x] CHK008 Are the race, read-only, old-project and plain-merge cases covered? [Coverage, Spec §Edge Cases]
- [x] CHK009 Is the planted fault tied to an observable failure? [Acceptance, Spec §US1 scenario 5]

## Non-Functional and Scope

- [x] CHK010 Is the studio's disabled action assigned to a named split? [Scope, Spec §Assumptions]
- [x] CHK011 Are no-provider, no-metric and no-new-record rules stated? [Governance, Spec §Assumptions] (gate 4c review 2026-12-25: met, Assumptions: no new record kind, no metric rows, no provider or network call)

## Notes

- Reviewed against spec and plan: all items met. The staging path is a read, so FR-002 names only keep and accept; the accept path re-checks in its save, which covers a rejection between stage and accept (scenario 3).
- Analyze fix: keep-as-alternative left unguarded (MG-509 gated contract, candidate_rejection_check.cpp:150-152); changing it needs an owner ruling.
- `/speckit-implement` reads checklist state but does not modify markers.
