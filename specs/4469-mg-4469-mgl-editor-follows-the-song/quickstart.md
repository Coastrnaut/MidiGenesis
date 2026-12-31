# Quickstart: MG-4469

After a Release build, in the build folder:

```text
ctest -R "backlog\.mg_4469|gui\.mgl|test_mgl|test_studio_branch_switch|test_studio_checkpoint|mg4350" --output-on-failure
```

| Requirement | Test on the person's way | Planted fault that must turn it red |
|---|---|---|
| FR-001 | `backlog.mg_4469.ac01_each_branch_its_text`: window, two branches with different texts, change, one letter, change back; both stored texts read from the file. A branch without a text: empty | no filling at a branch change |
| FR-002 | `backlog.mg_4469.ac02_showing_writes_nothing`: change there and back without typing; drafts, versions and save state are the same, and a branch without a text gets none | filling goes the way of typing |
| FR-003 | `backlog.mg_4469.ac03_text_before_the_change`: type and change at once, before any background save; and a branch change that is refused leaves the editor alone | the text is filled before the old branch is stored |
| FR-004 | `backlog.mg_4469.ac04_apply_needs_a_new_check`: dry run and first press on Apply on `main`, change; Apply is off, no version is made, the editor's Undo doesn't bring the old text | the first press on Apply is kept |
| FR-005 | `backlog.mg_4469.ac05_same_branch_not_refilled`: an edit in the piano roll and a background save while typing; text, caret and editor undo stay | filling at every change of the song |
| FR-006 | `backlog.mg_4469.ac06_text_without_a_place`: type without a song, open a song with its own text: offered, not stored; the button swaps | the typed text is dropped at opening; second: it is put in by itself |
| FR-006 | `backlog.mg_4469.ac06_waiting_text_stays`: with a text waiting, a second song folder is refused and another text is shown: the first text is still offered | the shown text takes its place |
| FR-007 | `backlog.mg_4469.ac07_session_takes_this_branch`: after a change "Start from MGL plan" takes the text of this branch | the supplier keeps the text from before |
| FR-008 | the guide check of the page, read by a person | - |

By hand, once: keyboard only, with a screen reader's names of the line and the button.
