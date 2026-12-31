# Window contract: MG-4958, paid path

No text is new. "X" is the name of the branch of the answer.

| Id | Where | Text (exists since) |
|---|---|---|
| W1 | AI verbs, a switch after Prepare or before the request leaves | `Nothing was sent: the song changed after this preview, so its answer could not be applied. Press Prepare for a new preview.` (MG-4805) |
| W2 | AI verbs, a result while another branch is in front | `This answer was made for another branch of the song (X), so it can't be applied here. You can show, copy, save or delete it.` (MG-5284) |
| W3 | AI verbs, the same, X is gone | `This answer was made for a branch that this song no longer has, so it can't be applied. You can show, copy, save or delete it.` (MG-5284) |
| W4 | AI verbs, X in front again | `Review the result, then Apply or Cancel. The song has not changed.` (MG-3589) |
| W5 | AI verbs, the scope line, in a song with more than one branch | `{scope}. Branch: X` ("Branch: X" is the text of the status bar, MG-382) |

The plan editor's field `planEditorBranch` holds the name of the branch in front until the person edits it.

Not shown: an answer whose branch is gone (W3) is recorded as "refused" with the code `ai.verb.branch_gone`.
