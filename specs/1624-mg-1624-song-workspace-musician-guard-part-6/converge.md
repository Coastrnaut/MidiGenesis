# Converge (first look, the builder's own): MG-1624

2026-12-31, branch feat/night-group-3 at f618e7ba0f, brought up to 511517af97 the same day. By reading only: nothing was built or run on this branch.

"Core" is `backlog.cap_0225.ac06_rescue_warns_what_is_lost`, "command line" is `workspace.rescue_procedure`, "window" is `test_mg1624_window_note`.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `rescueNote` in src/workspace/rescue_note.cpp with `checkpointDrafts()` of the store; `cmdExport` in src/cli_ws/ws_cli.cpp; `cmdSnapshot` in src/cli/studio/studio_commands.cpp; `cmdExport` in studio_album_export.cpp for mgproj; the window: FR-007 | core (3, 1, 1; an own version on the draft; an earlier version; more than 1000 versions), command line (mid, mgproj, json, snapshot, studio export mgproj; none for its mid, musicxml and dry run) | written, not run |
| FR-002 | the text in rescue_note.cpp | core, command line | written, not run |
| FR-003 | the same; a note that fails is said (`rescueNoteFailedText`) | core | written, not run |
| FR-004 | `exportWholeSong` is unchanged | command line (no `not_kept`) | written, not run |
| FR-005 | the note is made after the file was written, read-only | command line (json bytes equal the stored version) | written, not run |
| FR-006 | rescue_note.cpp | core (a damaged draft, also under a newer empty one) | written, not run |
| FR-007 | `saveProjectAs`, the recovery notice and the recovery copy in src/gui/mainwindow.cpp; `rescueNoteText`, `recoveryExportNote` in src/gui/document.cpp | window (savedCopy, recoveryCopy, recoveryExport, songWithoutAFolder); that a kept edit has no note is read only | written, not run |

After the outside converge (closeout/converge-group-3-outside.md, findings 1, 2, 6a and 8): the copy of a change that could not be stored
counts the last stored version too, the empty first version alone is no warning, and FR-007 and SC-004 name the two ways a person has (T014).
`saveProjectAs` keeps its note, although no command reaches it for a song in a song folder.

Expected on the test commits: core and command line fail or do not compile on 86fbec287b; the recovery-copy case of the window fails on bfbb09ba82. The
code is ace4fe4180, 96b60e76bb and 8da1557e34. The faults of SC-003 are not run (decision 484).

The first look found that `studio export --format mgproj` had no note, and that FR-001 promised it for every export. The first is built (T013:
test 71c23f6c00, red there; code 511517af97); FR-001 now names its ways, and MIDI and MusicXML of File > Export and `studio export` are left to the owner.

Gap found: T010 is half done: the README has the line and the field, the generated command catalogue, interface index and test lists are not renewed.

Open: every box, for a reader or a log (T011 first), the owner's yes to the texts (T012), and an outside converge.
