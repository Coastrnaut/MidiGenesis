# Critique Loop Requirements Quality Checklist: MG-374 Critique revision loop

**Purpose**: Unit tests for the requirements of the durable critique-revision loop. Standard depth; audience: lead
reviewer before merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [x] CHK001 - Are all fields of a round record enumerated, including target, before/after values, patch and decision? [Completeness, Spec §FR-001]
- [x] CHK002 - Are all stop reasons listed and is the stop record specified as written once? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the content of a kept-round candidate (cumulative versus single patch) specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the storage location of records (events, blobs, candidates) and the absence of a migration stated? [Completeness, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is "resume at the correct iteration" defined as the first round without a record, from the last kept version, with the same seeds? [Clarity, Spec §FR-004]
- [x] CHK006 - Is "no duplicate candidate commits" tied to a stated identity rule? [Clarity, Spec §FR-002, Clarifications]
- [x] CHK007 - Are the exact fields a citation must reproduce (metric, kind, track, bars, value, typical, deviation) specified? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the basis statement ("not a judgement of quality or taste") given verbatim or by a fixed reference? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 - Are round mechanics consistent with MG-219 (acceptance margin, patience, locked material)? [Consistency, Assumptions]
- [x] CHK010 - Is the tool offering consistent with the owner amendment (read/analyze only, at most 20 tools, staged changes only)? [Consistency, Spec §FR-006]
- [x] CHK011 - Is the in-process tool binding (instead of registry tools needing an opened project) justified consistently with MG-361 admission? [Consistency, Assumptions, research.md Decision 3]

## Acceptance Criteria Quality

- [x] CHK012 - Is the resume equivalence criterion measurable field by field? [Measurability, Spec §SC-001]
- [x] CHK013 - Are duplicate and fabricated-citation criteria expressed as exact counts? [Measurability, Spec §SC-002, §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are a crash between candidate storage and the round record and its recovery specified? [Recovery, Spec US2-2]
- [x] CHK015 - Are a stale base (head moved) and a reused loop id with another base addressed? [Edge Case, Spec Edge Cases]
- [x] CHK016 - Are zero-finding and locked-material cases defined? [Edge Case, Spec Edge Cases]
- [x] CHK017 - Are budget exhaustion and cancellation mid-loop defined (completed rounds kept)? [Exception Flow, Spec Edge Cases]

## Non-Functional, Privacy and Human Control

- [x] CHK018 - Is it explicit that records hold no prompt, response text, key or personal path? [Privacy, Spec §FR-009]
- [x] CHK019 - Is it explicit that the accepted song never changes and kept revisions need the person's approval? [Human control, Spec §FR-008]
- [x] CHK020 - Is each tool-loop turn counted against the shared budget stated? [Budget, Spec §FR-006]
- [x] CHK021 - Is the mock-only evidence limitation stated? [Evidence, Spec Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; classified bounded retries, frozen-base parallel workers with a single writer and shared budget, durable critique iterations, staged full-song variants and the three-mode session gate cross-checked against tests.
