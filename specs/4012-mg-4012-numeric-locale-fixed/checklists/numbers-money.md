# Numbers and money Checklist: Numbers are read the same on systems that use a decimal comma

**Purpose**: Requirements-quality review: which reads, the refusal rule, the cap acceptance point, skip reporting, Windows sameness, plants
**Created**: 2026-12-26
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/plain-decimal.md)

**Ownership**: reviewer-owned. `[x]` means an outside reader judged the item met; the author ticks none (lead's instruction).

## Requirement Completeness

- [ ] CHK001 - Does the Background table list every locale-dependent read of money, tokens or limits found by the search, with its program and today's result? [Completeness, Spec Background]
- [ ] CHK002 - Is it stated which listed reads move to the plain-decimal reader and which are fixed by the call only? [Completeness, Clarifications, Plan Design §3-4]
- [ ] CHK003 - Are the six places that make an application object named, with the paid tool among them? [Completeness, Spec §FR-003]
- [ ] CHK004 - Are token counts considered (are any read with these readers), and is the answer written down? [Gap]

## Requirement Clarity

- [ ] CHK005 - Is "plain decimal" defined in words a reader can apply without pattern syntax? [Clarity, Spec Key Entities, data-model]
- [ ] CHK006 - Is "refused with the option's existing message" tied to each option's present text, so no new text appears? [Clarity, Spec §FR-001]
- [ ] CHK007 - Is the cap acceptance point stated with its numbers (10, 1.90 → 1.9, 0.50 → 0.5, 5 cells) and its plant? [Clarity, Spec §FR-002, US1]

## Requirement Consistency

- [ ] CHK008 - Do the ledger's AC-1..AC-5, research's sentences and the new AC-6 map one to one onto the user stories and FRs? [Consistency]
- [ ] CHK009 - Is the brief's file name (XYY.md) against the file that holds the sentences (XSS.md) recorded? [Consistency, Spec Input]
- [ ] CHK010 - Do "--tempo is read to its end" (plan) and "an unreadable tempo is ignored as today" at ws_cli.cpp:2394 agree? [Consistency, Plan Design §3]

## Acceptance Criteria Quality

- [ ] CHK011 - Is "Skipped by name" defined (the printed line, the skip code, how CTest lists it) and is passing without running ruled out? [Measurability, Spec §FR-007, SC-004]
- [ ] CHK012 - Is the Linux CI rule that a skip fails there stated with how the job makes the locale? [Measurability, Spec Edge Cases, Plan Design §5]
- [ ] CHK013 - Does each plant name the test it turns red and the failure it shows? [Measurability, Spec §FR-009, Plan Testing]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are trailing text, a comma, a leading space, two points, a leading or trailing point and a sign all covered by the refusal rule? [Edge Case, US1 AS3]
- [ ] CHK015 - Is a run.json pinned before the change covered? [Coverage, US1 AS4]
- [ ] CHK016 - Is the ledger's "run AC-1 without the fix first" step and its outcome rule written down? [Coverage, Assumptions, Research R5]

## Non-Functional and Dependencies

- [ ] CHK017 - Is Windows byte identity stated with the reason it holds (same doubles for plain decimals)? [Non-Functional, Spec §FR-008, Plan Constitution Check]
- [ ] CHK018 - Is the Windows in-process locale test stated so it cannot pass when no comma locale exists there? [Coverage, Spec Edge Cases]
- [ ] CHK019 - Is the Qt-free rule for the new reader stated? [Constraint, Plan Technical Context]

## Notes

- `/speckit-implement` reads this file's state; it does not change the markers.
