# Requirements Quality Checklist: MG-328 MGL bridge

**Purpose**: Reviewer audit of the MGL bridge requirements (detach semantics, no destructive recompile, draft versus
accepted plan, regression, locks/revisions, offline, durability, human control, privacy, accessibility, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md) | [plan.md](../plan.md)

**Ownership**: `[x]` means the reviewer judged the requirements-quality criterion satisfied; generated items stay
unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Is a single plan authority named, and is the status of the score metadata mirror defined for each plan state? [Completeness, Spec §FR-001, §Clarifications]
- [x] CHK002 - Are all plan-driven paths that could recompile enumerated and required to refuse on a detached plan? [Completeness, Spec §FR-006]
- [x] CHK003 - Is the choice between "detach" and "explicit patches" stated with its rationale? [Completeness, Spec §Assumptions, §Clarifications]
- [x] CHK004 - Are draft save, restore and size limits specified? [Completeness, Spec §FR-007, §Edge Cases]

## Requirement Clarity

- [x] CHK005 - Is "changes music" (detach) distinguished from a lock-only change by an objective rule? [Clarity, Spec §FR-002, §FR-004]
- [x] CHK006 - Is the content of the detach reason defined and is the reason kept across further edits? [Clarity, Spec §US1/AC1, §US1/AC3]
- [x] CHK007 - Are the three user-visible plan states and the draft label worded precisely? [Clarity, Spec §FR-008, §US3/AC2]

## Requirement Consistency

- [x] CHK008 - Is compile defined as using the same stale and lock checks as MG-327 edits? [Consistency, Spec §FR-005]
- [x] CHK009 - Does "the pre-compile version stays in history" agree with the MG-327 undo semantics? [Consistency, Spec §US2/AC4]
- [x] CHK010 - Are legacy editor and workbench behaviours explicitly preserved? [Consistency, Spec §FR-009, §SC-004]

## Acceptance Criteria Quality

- [x] CHK011 - Can SC-001..SC-004 be measured by automated tests only? [Measurability, Spec §Success Criteria]
- [x] CHK012 - Is "no destructive recompile" stated as a falsifiable outcome (score byte-identical after plan-driven attempts)? [Measurability, Spec §SC-002, §Clarifications]

## Scenario and Edge Case Coverage

- [x] CHK013 - Are read-only, corrupt-plan and oversized-draft cases covered? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is a compile over locked material addressed? [Exception Flow, Spec §US2/AC3]
- [x] CHK015 - Is a stale compile (song changed after preview) addressed? [Exception Flow, Spec §US2/AC2]

## Non-Functional Requirements

- [x] CHK016 - Are offline/no-network and no-credential constraints stated for the plan and draft logic? [Security, Spec §FR-010]
- [x] CHK017 - Is accessible text required for the plan state and draft status? [Accessibility, Spec §FR-008]
- [x] CHK018 - Is draft durability bounded to explicit saves (no timer persistence claim)? [Durability, Spec §Assumptions]

## Dependencies and Evidence

- [x] CHK019 - Are dependencies on MG-320, MG-322, MG-327 and the MG-159/MG-293 compiler documented? [Dependency, Spec §Design basis]
- [x] CHK020 - Is it stated that evidence is automated and no musical-quality claim is made? [Evidence, plan §Constitution Check]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; one-version-per-gesture, plan detach on manual edits, hash-exact candidate acceptance, durable session record and host-bound MCP proposals cross-checked against tests.
