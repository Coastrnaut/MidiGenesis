# Converge: MG-4340 edits, copies, answers and files keep the mark

Read at 61dfbbc215, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001, US1/AC1, US1/AC2 | src/core/private_marks_follow.cpp:72 | `private.marks.edits`, `private.marks.life` | in the code; not run |
| FR-002, US1/AC3, SC-001 | src/core/private_marks_follow.cpp:202, src/workspace/service.cpp:402, src/gui/document.cpp:500 | `private.marks.edits` (at least 10 kinds) | in the code; not run |
| MG-4303 FR-014, "the person is told" | src/gui/mainwindow.cpp:2391 | `private.window.copied` | in the code; not run (window only) |
| FR-003, US1/AC4 | src/pianoroll/edit.cpp:241, src/core/private_marks.cpp:245 | `private.marks.other_song` | in the code; not run |
| FR-004, US2/AC1, SC-002 | include/midigenesis/core/private_marks.h:106, src/mgl/format.cpp:4, src/workspace/chart_project.cpp:2 | `private.export.text` | in the code; not run |
| FR-005, US2/AC2, US2/AC3 | src/core/private_marks.cpp:367, src/cli/studio/studio_core.cpp:1222, src/cli_ws/ws_cli.cpp:735, src/gui/mainwindow.cpp:2408, src/orchestration/candidates/candidate_export.cpp:131, src/cli/studio/studio_album_export.cpp:92 | `private.export.cli`, `private.export.window` | in the code; not run |
| FR-006 | src/gui/mainwindow.cpp:2372 | `private.export.import`, `private.export.window` | in the code; not run |
| FR-007, US3/AC1, US3/AC2 | src/workspace/service.cpp:387 | `private.answer`, `private.marks.actors` | in the code; not run |
| FR-008 | src/core/private_marks.cpp:367 | `private.marks.old`, `private.export.text` | in the code; not run |
| SC-003 | patches `marks-*`, `answer`, `export-*`, `window-copied` | each patch names its test | written; not applied to a build |

## Gaps

- The recovery copy takes the marks of the other branches too (src/gui/document.cpp:1800), but not when the song folder can't be read at that moment: then it keeps the marks of the song on screen, so that a song without marks doesn't come back as private.
- A copy that doesn't keep at least three notes of a marked figure in order isn't recognised as one (one or two notes pasted by hand). A note that keeps its number is always followed.
