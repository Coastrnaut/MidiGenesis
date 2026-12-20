# Lessons Requirements Checklist: MG-1975

**Purpose**: Unit tests for the requirements of the advisory prompt lessons
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Completeness

- [x] CHK001 - Are all five AC-4 lessons named with ids and in a fixed order? [Spec §FR-001, Data model]
- [x] CHK002 - Is the source of each lesson stated precisely (commit, file, section)? [Spec §FR-001]

## Clarity

- [x] CHK003 - Is the opt-in mechanism and its default defined? [Clarifications, Spec §FR-002]
- [x] CHK004 - Is the placement of the block in the request defined? [Clarifications, Contract]

## Consistency

- [x] CHK005 - Do spec, plan and contract agree that v1 requests never get the block? [Edge Cases, Research]

## Honest claims and privacy

- [x] CHK006 - Do the requirements forbid any claim that the lessons improve songs, and require the block to say so? [Spec §FR-003, SC-003]
- [x] CHK007 - Is it stated that nothing extra is sent unless opted in? [Spec §FR-004]
- [x] CHK008 - Is it stated that the lessons add no check, finding, refusal or score? [Spec §FR-005]

## Acceptance Criteria

- [x] CHK009 - Can "the test lists each one" be verified objectively (ids, texts, source in the rendered block)? [SC-001]
- [x] CHK010 - Is unchanged default output measurable (digest equality)? [SC-002]

## Dependencies

- [x] CHK011 - Is the relation to MG-1973's transition lesson stated? [Assumptions]
