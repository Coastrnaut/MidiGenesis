# Converge (first look, the builder's own): MG-1638

2026-12-31, branch feat/night-group-3 at f618e7ba0f. By reading only: nothing was built or run on this branch.

"Core" is `backlog.cap_0229.ac03_broken_draft_reopens_as_draft`, "window" is `test_mg1638_reopened_draft`.

| Item | Where | Test | State |
|---|---|---|---|
| FR-001 | `draftReopenReport` in src/workspace/draft_reopen.cpp; `announceReopenedDraft` in src/gui/mainwindow.cpp | core (all states), window | written, not run |
| FR-002 | `firstError` in draft_reopen.cpp | core (line 4 before line 9) | written, not run |
| FR-003 | `acceptedSequence` in the sentence | core (also a version that is not the newest) | written, not run |
| FR-004 | draft_reopen.cpp only parses and compiles a copy of the text | core (the opened song, byte for byte), window (brokenDraftOpensAsADraft) | written, not run |
| FR-005 | no writing call in draft_reopen.cpp | core (versions and checkpoints counted; read-only store) | written, not run |
| FR-006 | no path, no provider in the file | core (no slash in the sentence); SC-004 read in the code | written, not run |
| FR-007 | no saved draft gives `none` | core | written, not run |
| FR-008 | `isAppliedPlan` in draft_reopen.cpp | core (blank, applied, applied and edited by hand), window (appliedPlanIsNoUnsavedDraft) | written, not run |
| FR-009 | `announceReopenedDraft` after an opening and after a switch; `endReopenedDraftNotice`; the classic window adds the sentence to its status line | window (broken, classic window, unreadable, switch) | written, not run |
| FR-010 | `switchBranchInteractive`: the repair of main (texts stored first, each branch its own view), then the announcement | window (switchShowsTheBranchsOwnDraft), `test_branch_switch_brief`, `test_branch_switch_song_text` | written, not run |

Expected on the test commit (279eb4a38d): the core test does not compile (its header is missing) and the window test finds no notice. The code is
f6fff550dc and a80293896c. The merge f618e7ba0f joined FR-010 with the repair of main by hand; it is checked for syntax only.

After the outside converge (closeout/converge-group-3-outside.md, findings 3 and 7): the notice of an unreadable draft goes with a switch and comes
back with its branch, the branch in front repeats nothing, and a typed text in a read-only song is not called restored (T010).

Open: every box, for a reader or a log (T008 first), and the owner's yes to the texts (T009).
