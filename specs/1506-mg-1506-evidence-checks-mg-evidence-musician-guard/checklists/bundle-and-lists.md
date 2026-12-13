# Requirements Quality Checklist: Lists, bundles and sealed names

**Purpose**: Review of the written requirements before tasks
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

A tick means that the requirement is written well enough. It says nothing about the code. Reviewed by the feature agent, as
the project rules ask, right after the list was written; the note after each item gives the reason.

## Requirement Completeness

- [x] CHK001 - Are all accepted list formats named, with their columns? [Completeness, Spec §FR-002]
  - Two CSV forms and SHA256SUMS.
- [x] CHK002 - Is it defined what is compared for parts, the whole bundle, the files inside and the records beside it? [Completeness, Spec §FR-004..§FR-006]
  - One requirement for each.

## Requirement Clarity

- [x] CHK003 - Is "without joining" defined for memory and for files? [Ambiguity, Spec §Clarifications]
  - Memory yes, files no.
- [x] CHK004 - Is a sealed name defined by an exact rule? [Clarity, Spec §Clarifications]
  - "holdout" anywhere in the name, any letter case.

## Requirement Consistency

- [x] CHK005 - Do the requirement to list unlisted files and the rule never to name sealed ones agree? [Consistency, Spec §FR-003, §FR-007]
  - FR-007 wins: count only.

## Edge Case Coverage

- [x] CHK006 - Is it defined what happens to other files beside a bundle? [Gap]
  - Was missing; edge case added.
- [x] CHK007 - Is it defined whether the inside is checked when a part is wrong? [Gap]
  - Was only implied by FR-005; edge case added.
- [x] CHK008 - Are a missing list, parts without a list and rows that leave the folder covered? [Edge Case, Spec §Edge Cases]
  - All listed with their outcome.

## Acceptance Criteria Quality

- [x] CHK009 - Can "read-only" be measured? [Measurability, Spec §SC-002]
  - Same files and hashes before and after.

## Dependencies & Assumptions

- [x] CHK010 - Is the source of the parts list format stated? [Assumption, Spec §Assumptions]
  - Results repository, December 2026.
