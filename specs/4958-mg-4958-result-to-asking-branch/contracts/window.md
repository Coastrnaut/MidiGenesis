# Window contract: MG-4958, paid path

W6 and W7 are new. "X" is the name of the branch of the answer.

| Id | Where | Text (exists since) |
|---|---|---|
| W1 | AI verbs, a switch after Prepare or before the request leaves | `Nothing was sent: the window shows another branch now, and this preview was made for the one before. Press Prepare for a new preview.` (word 116, approved 2026-12-31, decision 497; when the song itself changed, MG-4805's sentence stays) |
| W2 | AI verbs, a stored answer that came back while another branch is in front | `This answer was made for another branch of the song (X), so it can't be applied here. You can show, copy, save or delete it.` (MG-5284) |
| W3 | AI verbs, the same, X is gone | `This answer was made for a branch that this song no longer has, so it can't be applied. You can show, copy, save or delete it.` (MG-5284) |
| W4 | AI verbs, X in front again | `Review the result, then Apply or Cancel. The song has not changed.` (MG-3589) |
| W5 | AI verbs, the scope line, in a song with more than one branch | `{scope}. Branch: X` ("Branch: X" is the text of the status bar, MG-382) |
| W6 | AI verbs, below the answer, one line for each answer laid aside | `An answer for the branch X is waiting in this tab. It is shown again when you go back to that branch.` (new; its screen-reader description is `Answers for other branches`) |
| W7 | AI verbs, a result that waits on the screen while another branch is in front | `This answer was made for another branch of the song (X), so it can't be applied here. Go back to that branch to apply it, or save the answer as a file.` (new: W2 names buttons that the tab shows only for an answer that wasn't used) |

When an answer comes back at the same moment as "Nothing was sent" (W1) or the failure of another request, the status line says that
first and W4 after it.

The plan editor's field `planEditorBranch` holds the name of the branch in front until the person edits it.

Not shown: an answer whose branch is gone (W3) is recorded as "refused" with the code `ai.verb.branch_gone`.
