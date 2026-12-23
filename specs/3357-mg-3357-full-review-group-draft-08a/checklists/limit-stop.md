# Limit Stop Requirements Checklist: MG-3357

**Purpose**: Review the requirements for the limit-stop record before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/limit-stop.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Reasons

- [ ] CHK001 Are the two reasons defined by observable failure codes or flags, with every code that maps to `output_limit` named? [Clarity, Spec §FR-002, research.md R1]
- [ ] CHK002 Is it stated which attempt of a window decides (the last one), and what a window kept after a repair is? [Clarity, Spec §FR-001, Edge Cases]
- [ ] CHK003 Are other failures (refusal, context window, budget, schema) excluded from the record or listed, and is that choice stated? [Gap, Spec §FR-002]

## Last verified draft

- [ ] CHK004 Is "last verified draft" defined so that a reader can tell which branch, revision and hash it is, including when a review stage runs? [Clarity, Clarifications, Spec §FR-001]
- [ ] CHK005 Is it defined what happens when no window was kept at all (the draft is the plan skeleton)? [Gap, Edge Cases]

## Durability and reopen

- [ ] CHK006 Is the order "drafts saved, event stored, report shown" stated, with the failure case? [Completeness, Spec §FR-003, Clarifications]
- [ ] CHK007 Is the event's kind, subject, payload size limit and cut rule specified? [Completeness, data-model.md]
- [ ] CHK008 Are the history JSON field and text line defined word for word, including several events on one revision? [Clarity, Spec §FR-004, Clarifications]

## Byte identity

- [ ] CHK009 Are all outputs that must stay byte-identical without a limit stop named (compose report, MCP report, events, history)? [Completeness, Spec §FR-005]
- [ ] CHK010 Are the compose CLI's JSON flag and text lines for a limit stop specified, with exit codes unchanged? [Clarity, plan Design, Clarifications]

## Interplay

- [ ] CHK011 Is the split between `time_stop.remaining` and `limit_stop.unfinished` stated without overlap? [Consistency, Edge Cases]
- [ ] CHK012 Is it stated that the review stage still runs after a limit stop and that its proposals are unchanged? [Consistency, Edge Cases]

## No resend

- [ ] CHK013 Is "no automatic resend or continuation" stated, with MG-1128 named as unchanged and the CX015-0174 amendment placed outside this feature? [Completeness, Spec §FR-007, Assumptions]

## Fixtures and planted faults

- [ ] CHK014 Are the two fixtures (one output-limit window; two kept windows then a tool-step limit) precise about windows, order and mock answers? [Measurability, Spec §US1, §US2]
- [ ] CHK015 Are both planted faults stated with the observable that catches them? [Measurability, Spec §US1 scenario 3, §US2 scenario 2]
- [ ] CHK016 Is the reopen step defined (a new service on the same folder, then the history command)? [Clarity, Spec §US1, plan]
- [ ] CHK017 Is each source ask traced, and is the 3 h size with a named split stated? [Traceability, Spec AC table, plan Complexity]

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001, CHK003: FR-002 now names every code and excludes the other failures.
- CHK002: FR-001 (last attempt) and Edge Cases (kept after repair). CHK004: Clarifications Q1.
- CHK005: Edge Cases (no window kept). CHK006: FR-003 and Clarifications Q2. CHK007: data-model.md.
- CHK008: FR-004 and Clarifications Q4. CHK009: FR-005 now names the MCP report. CHK010: FR-008 added.
- CHK011, CHK012: Edge Cases. CHK013: FR-007 and Assumptions.
- CHK014: US1 Independent Test now names the window and the mock; US2 names three windows of one track.
- CHK015: US1 scenario 3, US2 scenario 2. CHK016: US1 Independent Test (new service, history). CHK017: AC table, plan.
