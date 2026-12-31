# Research: The MGL editor shows the plan text of the song and branch in the window

Read in the code of 420db9ac30; nothing was run.

## R1 Which signal says that the place changed?

- **Decision**: `StudioDocument::changed` with a comparison of the place, as in MG-4467.
- **Rationale**: it comes after every attach and at the end of a branch change (`document.cpp:1397`), when the new branch's drafts are already there (`:1384`). The editor is connected to it already.
- **Alternatives**: filling in `MainWindow::switchBranchInteractive`: the Compare dock comes by that way too, but other callers of `switchBranch` don't.

## R2 Is typed text on the old branch by then?

- **Decision**: yes. `switchBranch` stores the drafts of the old branch first and refuses the change when it can't (`document.cpp:1364-1368`).

## R3 When does a song not take the text?

- No song folder, a read-only song, more than 1 MiB of text or more than 4 MiB of drafts in all (`src/workspace/plan_bridge.cpp:191-195`). The editor throws the answer away today (`mgl_editor.cpp:241`).

## R4 Who else sets or reads the text?

- `setPlanText`: the window after opening a song, and tests. `planText`: the composer session's supplier (`mainwindow.cpp:586`), which reads it when it is needed, so it follows by itself.

## To check first when building

- Existing tests that write into the window's editor and attach a song folder afterwards (`test_send_rights_routes.cpp`, `test_running_work_follows_offline.cpp`, `test_unsaved_answer_kept.cpp`) would find the text offered instead of shown. If one does, its order of steps changes, not the rule.
- `test_mgl_workspace.cpp` (`draftSurvivesReopen`) and `test_mgl_advanced_panel.cpp` make an editor on a song that is attached already: the editor fills itself when it is made.

## Not reproduced

The fault is read from the code. T001 reproduces it first.
