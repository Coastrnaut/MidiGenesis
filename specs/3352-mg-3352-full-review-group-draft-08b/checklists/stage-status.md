# Stage Status Requirements Checklist: MG-3352

**Purpose**: Review the requirements for per-stage statuses before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/stage-status.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Stage definitions and transitions

- [ ] CHK001 Are the three stages and the four status values defined, with which stage may be `not_requested`? [Clarity, Spec §FR-001, data-model.md]
- [ ] CHK002 Is the order of stages within one run and the reset of earlier statuses stated? [Completeness, Clarifications Q4, data-model.md]
- [ ] CHK003 Is it defined when plan is `done` (accepted after review) and `failed` (refused after the repair turn)? [Clarity, Edge Cases]

## No-notes rule

- [ ] CHK004 Is "a song with no notes" defined on the committed song, and is its code and exit number stated? [Clarity, Spec §FR-002, Clarifications Q1]
- [ ] CHK005 Is it stated that the draft revision of a song without notes stays saved and visible? [Gap, research.md R1]

## Export

- [ ] CHK006 Are the files of export, their write order and the stop at the first failure stated? [Completeness, Clarifications Q3]
- [ ] CHK007 Is the behaviour of `--plan-out` after a failed render stated, and is it consistent with FR-002? [Consistency, Clarifications Q5, Spec §FR-002]
- [ ] CHK008 Is the exit code after a failed write stated as unchanged, with the code it maps to? [Clarity, Spec §FR-003, contract]

## Durability

- [ ] CHK009 Is it stated that each status is saved before it is shown, and that the record is saved before and after the export write? [Completeness, Spec §FR-004]
- [ ] CHK010 Is the case "the flow record save itself fails" defined? [Gap]

## Recover offer

- [ ] CHK011 Are the offer's condition, fields and command lines defined, with "printed only, nothing runs"? [Clarity, Spec §FR-005, Clarifications Q2]
- [ ] CHK012 Is it stated that the offer contacts no provider, including on the resume command it names? [Consistency, Assumptions]

## Older records, schema and golden

- [ ] CHK013 Is the output for a flow record without `stages` defined word for word? [Clarity, Edge Cases, contract]
- [ ] CHK014 Are the changed output schemas and the golden that is regenerated named? [Completeness, Spec §FR-006, plan]
- [ ] CHK015 Is MIDI byte identity stated for songs that export today? [Completeness, Spec §FR-007, SC-004]

## Fixtures and planted faults

- [ ] CHK016 Are the three fixtures (no notes, recover, planted write error) precise about the seam they use and the observable? [Measurability, Spec §US1-US3, research.md R2-R3]
- [ ] CHK017 Are all four planted faults named with the observable that catches them? [Measurability, plan Tests]
- [ ] CHK018 Is each source ask traced to a story, and is the size with its split stated? [Traceability, Spec AC table, plan Complexity]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.
