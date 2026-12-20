# Requirements Quality Checklist: approval inbox replacement preview

**Purpose**: Unit tests for the requirements of MG-1454 (outcomes, history, reasons, panel, permissions)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer found the requirement-quality criterion met; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 Are both outcomes (offered with a replacement, refused with reasons) specified with what is stored for each? [Completeness, Spec §FR-001..003]
- [x] CHK002 Is it specified that the original stays listed and readable in every outcome? [Completeness, Spec §FR-004, SC-003]
- [x] CHK003 Are all refusal causes listed (overlap, missing note, lock, failed recheck) and the non-applicable items (plan, milestone, not stale, gone)? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK004 Is the repeated request (same candidate, same version) specified? [Completeness, Spec §FR-003, US1-3]

## Requirement Clarity

- [x] CHK005 Is "scope overlaps the approval" defined in checkable terms? [Clarity, Assumptions]
- [x] CHK006 Is the reason text format defined well enough that a lock refusal can be recognised? [Clarity, Clarifications]
- [x] CHK007 Are the row texts linking original and replacement defined exactly? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK008 Do the spec, the contract and the research agree that a lock elsewhere in the song does not refuse? [Consistency, research.md]
- [x] CHK009 Is the replacement's provenance consistent with "never a new provider result"? [Consistency, Clarifications, FR-006]

## Scenario Coverage and Non-Functional

- [x] CHK010 Are the panel's button, shortcut and status wording specified without relying on colour? [Accessibility, Spec §FR-005, Edge Cases]
- [x] CHK011 Is it stated who may ask (the person only) and what happens for another actor? [Security, Spec §FR-006, contract]
- [x] CHK012 Are the success criteria measurable for each planted case? [Measurability, Spec §SC-001..003]

## Notes

- Reviewed right after generation; CHK006 needed a spec fix (the lock reason wording).
