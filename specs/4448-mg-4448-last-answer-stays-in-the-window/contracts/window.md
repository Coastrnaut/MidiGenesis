# Words of the action's window and the question

| Case | Text |
|---|---|
| One answer, nothing else stored | The AI's answer arrived but is not stored in the song: *reason*. It is only in this window. Store the answer tries again; nothing is sent again. |
| Some stored | MG-4400's sentence ("*n* of *m* alternatives stored; they wait in Approvals. ... 1 more answer arrived but could not be stored: *reason*."), then: It is only in this window. Store the answer tries again; nothing is sent again. |
| Store works | The answer is stored; it waits in Approvals. The song has not changed. |
| Store works, refused answer | The answer is stored under Refused AI answers in AI activity. The song has not changed. |
| Store fails | Still not stored: *reason*. The answer stays in this window. |
| Beside the answer's buttons, while Create candidate and Preview again are off | Store or discard the answer first. |
| Several stored later | *n* answers are stored; they wait in Approvals or under Refused AI answers. The song has not changed. |
| Several still not stored | Still not stored: *reason*. *n* answers stay in this window. |
| Discarded | You discarded the answer. Nothing was sent again. The song has not changed. |
| Copy saved | A copy of the answer is in *file*. The answer itself is still not stored in the song. |
| Copy not saved | The copy could not be written: *reason*. The answer stays in this window. |

Buttons: "&Store the answer", "Cop&y the answer", "Save to &file...". With several unstored answers the number stands in place of "The AI's answer" / "1 more answer".

**Question** (warning, object name `actionAnswerDropBox`)

- Title: The AI's answer isn't saved
- Text: An answer of *action, target* could not be stored in the song: *reason*. If you close now, it is lost.
- Second line: Go back lets you store it when the song can be written, or copy it.
- Buttons: Discard the answer | Go back (default, Escape)

Studio not closed: "Not closed: an AI answer isn't saved in the song." (as MG-4399)
