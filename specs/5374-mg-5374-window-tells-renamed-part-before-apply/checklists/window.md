# Window Checklist: The studio says before a plan is applied that a renamed part gets new notes

**Purpose**: Are the requirements for the line in the two windows complete, clear and testable?
**Created**: 2026-12-30
**Feature**: [spec.md](../spec.md)

**Ownership**: the boxes belong to an independent reader; `[x]` means that the requirement is written well enough, not that it is built.

## Completeness

- [ ] CHK001 Is it defined for both windows where the line stands, when it comes and when it goes away? [Completeness, Spec FR-001, FR-002, contracts/line.md]
- [ ] CHK002 Is every word of the line written down? [Completeness, contracts/line.md]

## Clarity

- [ ] CHK003 Is "before Apply" clear for the workbench, which has no Apply for a loaded plan? [Clarity, Clarifications, US2]
- [ ] CHK004 Is it clear that the line neither asks nor blocks? [Clarity, Edge Cases, Spec FR-006]

## Consistency

- [ ] CHK005 Do the condition and the names agree with MG-5373? [Consistency, Spec FR-003, FR-004]
- [ ] CHK006 Is the reason given why the line leaves out the stable mode? [Consistency, Assumptions]

## Coverage

- [ ] CHK007 Are a plan with errors, an unreadable text, an empty song and a song that changes meanwhile addressed? [Coverage, Edge Cases]
- [ ] CHK008 Are assistive technology and independence from colour required? [Coverage, Spec FR-005]

## Measurability

- [ ] CHK009 Can each success criterion be decided from the text of the windows and the song? [Measurability, SC-001 to SC-004]

## Notes

- Boxes are ticked one at a time from a written report of the independent reader, named with its sha256 (tick rule).
