# Rounds Inventory Review Checklist: Remove rounds 1 (RP-233)

**Purpose**: Unit tests for the requirements of RP-233: match definition, classification, allow-list safety, recount,
plain English.
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item. Depth standard; audience research
lead before implement.

## Match Definition

- [x] CHK001 Is the term list given word by word, with whole-word and any-case matching defined in plain English? [Clarity, Spec §Terms, FR-001]
- [x] CHK002 Are examples given of what matches and what does not (`around`, `r6_stats`, `Round 6`, `review-round15`)? [Clarity, Spec §Terms]
- [x] CHK003 Is the underscore-joined-name limit stated with how it is reported? [Edge Case, Spec §Edge Cases]
- [x] CHK004 Are both text matches and path matches in scope, with line 0 for paths? [Completeness, Spec §FR-002, data-model]

## Classification

- [x] CHK005 Is every reason value defined, including parked and this-inventory? [Completeness, Spec §Terms]
- [x] CHK006 Is a single precedence order defined for rows where several reasons apply? [Consistency, Spec §Clarifications, research.md D3]
- [x] CHK007 Are dated records' handling (kept, not reworded) and its owner basis stated? [Clarity, Spec §Clarifications]
- [x] CHK008 Is the frozen-name case (live text naming a kept path) defined? [Coverage, Spec §FR-005]
- [x] CHK009 Are other-meaning uses (Python `round(`, English phrases) listed concretely? [Clarity, Spec §FR-006, research.md D3]
- [x] CHK010 Is "gated-spec" defined with a checkable rule? [Measurability, Spec §Clarifications]
- [x] CHK011 Is the acceptance's "paper pin" reason mapped to a defined value? [Consistency, Spec §Terms]

## Allow-list Safety

- [x] CHK012 Is the allow-list format (kinds, columns, header, sort) fixed in a contract? [Completeness, contracts/allow-list.md]
- [x] CHK013 Is "no live row covered" and "every kept row covered" stated as measurable criteria? [Measurability, Spec §SC-003, FR-008]
- [x] CHK014 Are the owner 18:22 items (literature review-round files, repath-protected round6 file) required to be covered? [Coverage, Spec §US2]
- [x] CHK015 Is the boundary with engineering's B25/B27 scope (code paths, scripts/experiments) stated? [Scope, Spec §Clarifications, contracts/allow-list.md]

## Recount and Safety

- [x] CHK016 Is the recount command required to be one line with fixed words and a holdout exclusion? [Clarity, Spec §FR-009, FR-011]
- [x] CHK017 Is the comparison with the allocation baseline (285 / 925 / 32,822 / 129 / 2,915) required with reasons? [Completeness, Spec §FR-009]
- [x] CHK018 Is the no-read rule for rulings-2026-12-10.md handled so no content is quoted? [Coverage, research.md D5]
- [x] CHK019 Is read-only treatment of repath.cpp and frozen.json and the no-rename rule measurable? [Measurability, Spec §FR-010, SC-004]

## Plain English and Traceability

- [x] CHK020 Are the owner's words quoted verbatim with times? [Traceability, Spec §Owner basis]
- [x] CHK021 Is the reliance on RP-189's file list and classes stated as an assumption with its source? [Dependency, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
