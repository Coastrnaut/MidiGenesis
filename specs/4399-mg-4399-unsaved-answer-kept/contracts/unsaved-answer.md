# Contract: unsaved answers (MG-4399)

`ComposerSessionService`
- `int unsavedAnswers() const`: 0 while a run is under way.
- `bool saveUnsavedAnswers()`: one try; true when nothing is unsaved afterwards. Never sends anything. Emits `updated()` when a change was
  saved.

Status texts (translated, in the composer panel):
- saved: "The answer that could not be saved before is saved in the song now. It can be approved or rejected."
- refused start: "Not started: %n change(s) of the last AI answer are not saved in the song yet. Approve or reject them, or start again
  when the song can be saved. Nothing was sent."
- nothing to list: "The answer that could not be stored brought no change that can be approved."

Closing question (`sessionAnswerDropBox`): title "The AI's answer isn't saved"; text "%n change(s) of the composer session's last AI answer
could not be saved in the song. If you close the studio now, they are lost."; "Go back lets you approve them, or save the song and try
again."; buttons "Discard the answer" and "Go back" (default, Escape). After Go back the status bar says "Not closed: an AI answer isn't
saved in the song."

| # | Situation | Outcome | Test |
|---|---|---|---|
| 1 | file free again, any save | stored, status says so | savedWithTheSong |
| 2 | the same after an edit | stored on the older version, song unchanged by it | savedAfterAnEdit |
| 3 | reopened | listed for approval | savedAfterAnEdit |
| 4 | close, still locked, Go back / Escape | window open, answer listed | closingAsks |
| 5 | close, still locked, Discard | window closes | closingAsks |
| 6 | close, file free | stored, no question | closingSavesFirst |
| 7 | close, nothing unsaved | no question | closingSavesFirst |
| 8 | the answer brought no change | nothing said to be listed or saved | nothingToList |
| 9 | close, another branch shown, or no song folder | the question comes | closingAsksWithoutAPlaceToSave |
| 10 | start with an unsaved answer | refused, nothing sent, answer listed | startKeepsTheAnswer |
