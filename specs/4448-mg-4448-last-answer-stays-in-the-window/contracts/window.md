# Words of the action's window and the question

| Case | Text |
|---|---|
| One answer, nothing else stored | The AI's answer arrived but is not stored in the song: *reason*. It is only in this window. Store the answer tries again; nothing is sent again. |
| Some stored | *n* of *m* alternatives are stored and wait in Approvals. 1 more answer arrived but is not stored in the song: *reason*. It is only in this window. Store the answer tries again; nothing is sent again. |
| Store works | The answer is stored; it waits in Approvals. The song has not changed. |
| Store works, refused answer | The answer is stored under Refused AI answers in AI activity. The song has not changed. |
| Store fails | Still not stored: *reason*. The answer stays in this window. |
| Beside Create candidate while off | Store or discard the answer first. |

Buttons: "&Store the answer", "Cop&y the answer". With several unstored answers the number stands in place of "The AI's answer" / "1 more answer".

**Question** (warning, object name `actionAnswerDropBox`)

- Title: The AI's answer isn't saved
- Text: An answer of *action, target* could not be stored in the song: *reason*. If you close now, it is lost.
- Second line: Go back lets you store it when the song can be written, or copy it.
- Buttons: Discard the answer | Go back (default, Escape)

Studio not closed: "Not closed: an AI answer isn't saved in the song." (as MG-4399)
