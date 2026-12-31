# Implementation Plan: Every studio window keeps its unsaved song in a recovery file of its own

**Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

## Summary

MG-4496 marks the file that a window uses, by a named lock and a list inside the program. A second window now looks at the answer: when the usual file is in use, it takes the first free name beside it. No new class and no new file format.

## Technical Context

C++20, Qt Widgets. `src/gui/document.h`, `src/gui/document.cpp`, `src/gui/mainwindow.h`, `src/gui/mainwindow.cpp`. Tests: `test_mg4877_window_journals` (the real window offscreen, and two real programs that are stopped).

## Constitution Check

No connection, no request, no MIDI, `mg_core` unchanged. No person's file is changed or deleted without a save, a close or the confirmed Discard. Pass.

## Design by requirement

- **FR-001, FR-002, FR-003** The window asks for the mark of the usual file. Without it, it takes the first free name, as after "No" (MG-1632). The mark goes when the window or the program ends.
- **FR-004** While the question is open, the timed autosave does nothing.
- **FR-005** After a song folder is opened, the mark is given back, unless this window has unsaved work in the file.
- **FR-006, FR-007** When the restored file refuses the write, the window takes a free name and keeps the mark of the old file. The rule that deletes the window's file deletes both.
- **FR-008** No text changes. The sentence "Autosave is off in this window because no free journal name was found." is shown in one more case.

## Plants

| Plant | Back to the behaviour before | Must turn red |
|---|---|---|
| P1 | the window goes on with the usual file although it is in use | `twoProgramsKilled`, `eachWindowWritesItsOwn` |
| P2 | a window with a song folder keeps the mark | `aWindowWithASongFolderHoldsNoFile` |
| P3 | the autosave runs while the question is open | `autosaveWhileTheQuestionIsOpen` |
| P4 | no new file after the restored one refuses | `aRestoredFileThatIsReadOnly` |

P1, P3 and P4 are the behaviour at 24c25eabc0, so the tests are red there. P2 needs a plant.

## Works with

- MG-5305 has the same acceptance as User Story 1, scenario 3.
- MG-4459 is User Story 1, scenario 4. MG-4355 (a kept song and later work both stay) is MG-4496 FR-010 with MG-1632.
- MG-5164: its first story is MG-4496 FR-007. Its second one (a lock that can't be made) is open.
