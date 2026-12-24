# Contract: unsaved answers (MG-4399)

`ComposerSessionService`
- `int unsavedAnswers() const`: during a run, the changes that arrived and are not stored.
- `bool paidRequestRuns() const`: a request to an AI that is no stand-in is under way.
- `bool saveUnsavedAnswers()`: one try; true when nothing is unsaved afterwards. Never sends anything. Emits `updated()` when a change was
  saved.

Status texts (translated, in the composer panel):
- saved: "The answer that could not be saved before is saved in the song now. It can be approved or rejected."
- refused start: "Not started: %n change(s) of the last AI answer are not saved in the song yet. Approve or reject them, or start again
  when the song can be saved. Nothing was sent."
- nothing to list: "The answer that could not be stored brought no change that can be approved."

Closing question (`sessionAnswerDropBox`): title "The AI's answer isn't saved"; text "%n change(s) of the composer session's last AI answer
could not be saved in the song. If you close the studio now, they are lost."; "Go back lets you approve them, or save the song and try
again." (during a run: "Go back lets the run finish; then you can approve them."); buttons "Discard the answer" and "Go back" (default,
Escape). After Go back the status bar says "Not closed: an AI answer isn't
saved in the song."

Question about a running paid request (`sessionRequestRunsBox`): title "The AI is still working"; text "A paid request to the AI is still
running. If you stop it, it may be charged all the same, and its answer may not arrive. You will be asked about every answer that has
arrived."; buttons "Stop the request and close" and "Keep the window open" (default, Escape). Status bar: "Not closed: an AI request is
running." or "The studio closes when the AI request has stopped."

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
| 10 | start with an unsaved answer, song folder | one more try; when it fails, refused, nothing sent, answer listed | startKeepsTheAnswer |
| 10b | start with an unsaved answer, no song folder or read-only | asked first: Go back (default), Save as..., Discard the answer (MG-4441) | (MG-4441) |
| 11 | close during a run, song folder, tools on | no question for a stand-in; the answer is listed on reopening | closingDuringARun |
| 12 | close during a run, no song folder, tools on or off | the question comes; Go back leaves the run going | closingDuringARun |
| 13 | close during a paid request | "The AI is still working"; stop closes the window when the run has ended, after the question about an answer that had arrived | closingDuringAPaidRequest |
| 14 | Cancel or going offline during a run, no song folder | what had arrived is listed; the close asks | stoppingKeepsWhatArrived |
| 15 | close while the run goes on after the plan was decided | no question about the plan | decidedPlanIsNotUnsaved |
