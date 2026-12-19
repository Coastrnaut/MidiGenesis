# Requirements Quality Checklist: Theme search (MG-1480)

**Purpose**: Unit tests for the requirements of the theme search (inversion definition, type naming, de-duplication,
roles, report schema)
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 Is the inversion defined (mirror point, rhythm kept, out-of-range pitches)? [Completeness, Spec §FR-001, research R1]
- [ ] CHK002 Are all hit fields listed? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the report schema name and shape specified? [Completeness, Spec §FR-006, contract]

## Requirement Clarity

- [ ] CHK004 Is the type naming for inverted hits unambiguous for every MG-680 type? [Clarity, Spec §FR-002]
- [ ] CHK005 Is "same place" for de-duplication defined? [Clarity, Spec §FR-003]
- [ ] CHK006 Is the hit order fully specified (all tie-breaks)? [Clarity, Spec §FR-005]

## Requirement Consistency

- [ ] CHK007 Do the source rules (direct source listed once; inverted never source) agree across clarifications, FR-004 and edge cases? [Consistency]
- [ ] CHK008 Is "role" defined the same way in the clarifications and the data model? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK009 Is the planted song described well enough that SC-001 and the MG-680-only fail case are measurable? [Measurability, Spec §US1, §SC-002]

## Scenario and Edge Case Coverage

- [ ] CHK010 Are symmetric themes, drums, voice crossings, and bad theme sizes covered? [Coverage, Edge Cases]

## Non-Functional and Constraints

- [ ] CHK011 Is "MG-680/687 reports unchanged" stated, with determinism and Qt-free core? [Spec §FR-006, §FR-007]
- [ ] CHK012 Are out-of-scope items (retrograde, CLI/MCP) stated? [Scope, Clarifications, Assumptions]
