# Guide Checklist: Reading which section failed (MG-2608)

**Purpose**: Unit tests for the requirements of the guide paragraph and its test (reviewer, standard)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it is not implementation progress.

## Requirement Completeness

- [x] CHK001 - Are the report fields the guide must name listed, with where they come from? [Completeness, Spec §FR-001, research]
- [x] CHK002 - Is the whole-song view (asks list, hard-violation count, section -1) specified next to the section view? [Completeness, Spec §FR-002]
- [x] CHK003 - Are the four role statements quoted exactly so they can be found? [Completeness, Spec §FR-006, contract]

## Requirement Clarity

- [x] CHK004 - Is bar counting stated (from 0, end bar not included)? [Clarity, Clarifications]
- [x] CHK005 - Is the planted "reverted" guide defined reproducibly (marked text removed)? [Clarity, Spec §FR-005]
- [x] CHK006 - Is the test brief that fails one section and one whole-song item defined? [Clarity, research]

## Consistency

- [x] CHK007 - Is the paragraph consistent with the MG-640 check's rules (no dotted names that read as tools or metrics, no quality claims)? [Consistency, Spec §FR-007, research]
- [x] CHK008 - Is the placement (S4 Measure) consistent with where the guide already names the adherence command? [Consistency, Assumptions]

## Acceptance Criteria Quality

- [x] CHK009 - Are SC-001..SC-004 countable? [Measurability, Spec §SC]
- [x] CHK010 - Does the ledger fail condition (MG-640 behaviour reverted) map to the planted guide? [Traceability, Spec §FR-005]

## Edge Cases and Non-Functional

- [x] CHK011 - Is guide drift from the product (a named field missing from the real report) covered? [Edge Case, Spec §FR-003]
- [x] CHK012 - Are no-product-change and offline stated? [Spec §FR-008]
- [x] CHK013 - Is the evidence (test names, pass lines) named? [Traceability, quickstart]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
