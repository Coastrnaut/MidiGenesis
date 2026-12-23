# Converge: MG-4341 private parts in the window and on the command line

Read at af83ffc220, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001, US1/AC1, SC-001 | src/gui/mainwindow.cpp:1007, src/gui/private_marks_panel.cpp:157 | `private.window.marks` | in the code; not run |
| FR-002 | src/gui/track_manager_panel.cpp:169, src/gui/section_edit_panel.cpp:182, src/gui/pianoroll_accessible.cpp:79 | `private.window.marks` | in the code; not run |
| FR-003, US1/AC2 | src/gui/private_marks_panel.cpp:182 | `private.window.marks` | in the code; not run |
| FR-004, US1/AC3 | src/gui/private_marks_panel.cpp:145, src/workspace/private_present.cpp:171 | `private.window.marks`, `private.window.sent_before` | in the code; not run |
| FR-005, US2/AC1, US2/AC2, SC-002 | src/gui/private_line.cpp:11, src/gui/ai_verb_panel.cpp:149, src/gui/brief_editor.cpp:374, src/gui/brief_panel.cpp:137, src/gui/context_action_dialog.cpp:125, src/gui/revision_request_panel.cpp:120, src/gui/composer_session.cpp:1558 | `private.window.line` | in the code; not run |
| FR-006, US3/AC1, US3/AC3 | src/cli/studio/studio_private.cpp:62, src/cli/studio/studio_private.cpp:93, src/cli/studio/studio_private.cpp:134, src/cli/studio/studio_private.cpp:150 | `private.cli.person` | in the code; not run |
| FR-007, US3/AC2 | src/cli/studio/studio_private.cpp:65 | `private.cli.assistant` | in the code; not run |
| FR-008 | src/shell/levels.cpp:101, src/shell/palette.cpp:300, the lists in resources/ and tests/ | the parity, `ux.*` and catalogue tests | lists kept by hand are done; the generated ones are made after the build |
| SC-003 | patches `cli-*`, `window-marks`, `window-sent-before`, `window-line` | each patch names its test | written; not applied to a build |

## Gaps

- The generated lists (inventory, command catalogue, action audit, interface index, threat model) can only be made with the built programs.
