# Doors Checklist: A song that did not close normally is asked about from every door (MG-4350)

**Purpose**: Unit tests for the requirements' wording: doors, answers, after-open steps, the branch last worked on, the
order with MG-4349, out-of-scope doors, offline, planted faults
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer found the requirement's wording sufficient; it does not mean the code is done. Boxes are left open
for the lead's or a reader's review (the lead, 2026-12-23).

## Requirement Completeness

- [x] CHK001 - Is every way a song folder enters the window today listed, each with whether it asks? [Completeness, Spec §FR-001, contracts/doors.md] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK002 - Are all after-open steps named, so that "the same care" for a New Song way can be checked item by item? [Completeness, Spec §FR-004] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK003 - Is the answer to each of the three choices (and Escape, closing the box) stated with what is written and what is not? [Completeness, Spec §FR-003, US1 scenarios 2-3] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK004 - Is it stated what happens to the question when the open is cancelled before it (MG-4049 Cancel, MG-4349 Cancel)? [Completeness, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Clarity

- [x] CHK005 - Is "not now" defined as specific answers (Open read-only, Escape, closing the box) rather than left as a phrase? [Clarity, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] CHK006 - Is "the branch last worked on" defined measurably (the newest checkpoint; main on a tie or with none; archived skipped)? [Clarity, Spec §FR-005, data-model.md] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; CHK021 again once fix/studio-kept-answers arrives
- [x] CHK007 - Is "a window that has the question on" defined (the program's window outside the smoke test) so tests know when to expect it? [Clarity, Spec §FR-002, Clarifications] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Consistency

- [x] CHK008 - Do FR-005 (open on the branch last worked on) and MG-4049's rule for a damaged song (main's newest intact version) agree without overlap? [Consistency, Spec §FR-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK009 - Is the order with MG-4349 the same in FR-007, the Edge Cases and contracts/doors.md? [Consistency, Spec §FR-007] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK010 - Do the "asked once per open" wording (FR-002) and SC-001's "exactly once" match? [Consistency, Spec §FR-002, §SC-001] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Acceptance Criteria Quality

- [x] CHK011 - Is "writes nothing" measurable (the song file byte-identical) and named for both Open read-only and Escape? [Measurability, Spec §SC-002] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] CHK012 - Does each acceptance part have its own planted fault that is named with the test it must break? [Measurability, Spec §SC-005, quickstart.md] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; CHK021 again once fix/studio-kept-answers arrives
- [x] CHK013 - Is the acceptance path the person's way (the window offscreen with the question on), not only the document function? [Acceptance Criteria, Spec §FR-008] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK014 - Are a second instance holding the lock, a damaged song and an Export with a cancelled file dialog each given an outcome? [Coverage, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK015 - Is the case of two opens at once (a door while another open runs) covered? [Coverage, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK016 - Is the plan text of the branch last worked on covered both when the person closed normally and after a crash? [Coverage, Spec §FR-006, Gap] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Scope, Dependencies, Non-Functional

- [x] CHK017 - Are the doors that do not exist today (File > Open, drop, double click, second window) named out of scope and never counted as passing? [Scope, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK018 - Is it stated that no door contacts a provider or sends anything, and that locks and stale revisions are refused as today? [Non-Functional, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK019 - Is MG-4355 (the kept legacy recovery journal) stated as outside this feature with a reason? [Scope, Spec §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK020 - Are the dependencies (MG-346, MG-3816, MG-4049, MG-4349, MG-325) named? [Dependency, checklists/requirements.md Notes] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [ ] CHK021 Which public page names this behaviour, and does it change with this feature? (open: added by the record builder, PM rule of 2026-12-23; a reader answers it) -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look; CHK021 again once fix/studio-kept-answers arrives

## Notes

- `/speckit-implement` reads these boxes but does not change them.
