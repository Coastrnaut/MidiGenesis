# Async Jobs Requirements Quality Checklist: MG-547 Async jobs

**Purpose**: Unit tests for the requirements of bounded jobs, UI-thread rules and cancellation (reviewer, before merge)
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not
mean implementation is complete. Generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are the worker-count and queue bounds stated with exact limits and defaults? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the behaviour for a submission to a full queue and after shutdown specified, including the error codes? [Completeness, Spec §FR-001]
- [x] CHK003 - Are all final job states and their transitions enumerated? [Completeness, Spec §FR-003, data-model.md]
- [x] CHK004 - Is the fate of a result returned by a job cancelled while running specified? [Completeness, Spec Clarifications]
- [x] CHK005 - Are the guard points for networking and generation named explicitly? [Completeness, Spec §FR-007, §FR-008]
- [x] CHK006 - Is the relation to the drag-release durable store (writer thread) and its badge rules stated? [Completeness, Spec §FR-009]

## Requirement Clarity

- [x] CHK007 - Is "prioritize UI" made concrete as priority classes with a defined order and tie rule? [Clarity, Spec §FR-002]
- [x] CHK008 - Is "heavy generation" defined by named entry points rather than an adjective? [Clarity, Spec §FR-008]
- [x] CHK009 - Is it clear that cancellation is cooperative and threads are never terminated? [Clarity, Spec Non-goals]
- [x] CHK010 - Is the inactive behaviour of the guards when no UI thread is registered stated? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Do the job-list states in the GUI requirement match the scheduler's states (plus timeout)? [Consistency, Spec §FR-005, §FR-003]
- [x] CHK012 - Is refusing networking but only recording generation justified consistently with section 4 of autocreator.md? [Consistency, Spec Assumptions]
- [x] CHK013 - Are the default worker count and the "leave a core for UI and writer" assumption consistent? [Consistency, Spec Assumptions]

## Acceptance Criteria Quality

- [x] CHK014 - Is cancellation evidence defined with a sample size and statistics (p50/p95/max)? [Measurability, Spec §SC-003]
- [x] CHK015 - Is UI responsiveness under saturation defined as a measurable turnaround with the 100 ms reference and honest-miss rule? [Measurability, Spec §SC-004, §NFR-002]
- [x] CHK016 - Can "never more than N running" be verified from recorded counters? [Measurability, Spec §SC-001, §FR-004]

## Scenario Coverage

- [x] CHK017 - Are cancel-before-start, cancel-while-running and shutdown scenarios all covered? [Coverage, Spec US2]
- [x] CHK018 - Is the retry-after-failure path (re-queue) addressed? [Coverage, Spec Edge Cases]
- [x] CHK019 - Is a job body that throws addressed? [Coverage, Exception Flow, Spec Edge Cases]

## Non-Functional Requirements

- [x] CHK020 - Is the Qt-free/network-free constraint on the scheduler stated with how it is proved (core-only build)? [Non-functional, Spec §NFR-001]
- [x] CHK021 - Are privacy and network-policy effects addressed (the guard adds a refusal only; no new outbound path)? [Gap, Security]
- [x] CHK022 - Is it stated that nothing new is persisted and no workspace revision is created by the job list? [Durability, Spec Clarifications]
- [x] CHK023 - Are keyboard/accessibility effects of the job list (state text) considered unchanged or specified? [Gap, Accessibility]

## Dependencies & Assumptions

- [x] CHK024 - Is the dependency on the off-UI-thread durable store fix (committed before this feature) recorded? [Dependency, Spec Context]
- [x] CHK025 - Is the exclusion of the coordinator's own role pool and the writer thread from the scheduler justified? [Assumption, Spec Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; measured on a loaded host with labels; misses reported as misses; the 1M .mgproj import failure is a recorded defect (fix in progress)
