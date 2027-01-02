# Moved-section checklist: A part made for one section is not placed under another without a word (MG-4967)

**Purpose**: Test how well the requirements are written: what counts as moved, the routes, the unchanged cases
**Created**: 2026-12-25
**Feature**: [spec.md](../spec.md)

**Ownership**: the outside reader ticks a box when the requirement is written well enough. The builder leaves every box open.

## What counts as moved

- [x] CHK001 Is a move told from a rename by a rule that can be tested? [Clarity, Spec FR-002]
- [x] CHK002 Is it specified what is compared in a song without sections? [Completeness, Spec FR-003]
- [x] CHK003 Are two sections with the same name, a deleted section and a section without a name covered? [Coverage, Edge Cases]
- [x] CHK004 Is the known limit (moved and renamed at the same time) stated? [Clarity, Edge Cases]

## Routes

- [x] CHK005 Is every route that places something on a newer song listed with its answer before and now? [Completeness, Spec FR-008, Research]
- [x] CHK006 Is it specified for each kind of route whether it refuses, makes no replacement, or only names the move? [Consistency, Spec FR-004, FR-005, FR-006]
- [x] CHK007 Is it specified what stays stored after a refusal? [Completeness, Spec FR-004, FR-005]
- [x] CHK008 Are the words fixed with bars, old and new section? [Clarity, Contract]

## Unchanged cases

- [x] CHK009 Are the decisions of MG-1238, MG-1239, MG-1240 and MG-2169 kept without contradiction? [Consistency, Clarifications, Spec FR-002, FR-003, FR-006]
- [x] CHK010 Are changes outside the proposal's bars and ordinary edits of other tracks defined as no reason? [Coverage, Spec FR-003, FR-007]
- [x] CHK011 Are the success criteria measurable for refusals, accepted cases and planted faults? [Measurability, Spec SC-001, SC-002, SC-003]
- [x] CHK012 Is the deviation from the research proposal documented with its reason? [Assumption, Spec Assumptions, Research]
