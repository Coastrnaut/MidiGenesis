# Marking Checklist: Tool answers with text from a song say that it is data

**Purpose**: Are the requirements for the marked answers, their description and the kept list complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is it defined for every tool whether its answer is marked, and who decides for a new tool? [Completeness, Spec FR-001, FR-002, FR-004, Edge Cases]
- [ ] CHK002 Is the field's name, type and only value written down, for the answer and for its description? [Completeness, contracts/field.md]
- [ ] CHK003 Are both servers of the studio named with what happens to their answers? [Completeness, Assumptions]

## Clarity

- [ ] CHK004 Is "song text" defined well enough to decide the doubtful cases (fixed names, ids, file bytes, text that the caller sent)? [Clarity, Key Entities, Edge Cases]
- [ ] CHK005 Is it clear why a tool that seldom holds song text is marked always? [Clarity, Edge Cases, Clarifications]

## Consistency

- [ ] CHK006 Do the spec and the plan agree that the studio's own role requests don't change? [Consistency, Spec FR-006, research.md]
- [ ] CHK007 Is the border to MG-1154 and MG-4283 stated? [Consistency, Input, Assumptions]

## Coverage

- [ ] CHK008 Are error answers, readable texts and resources addressed? [Coverage, Edge Cases, Assumptions]
- [ ] CHK009 Is it said that the field gives no protection by itself? [Coverage, Assumptions]

## Measurability

- [ ] CHK010 Can each success criterion be decided from answers, the listing and the kept list? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (tick rule).
