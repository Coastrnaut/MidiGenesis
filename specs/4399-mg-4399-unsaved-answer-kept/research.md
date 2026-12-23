# Research: MG-4399

## R1. When does the session save today?

- Finding: `persist()` runs after a run, a decision and a cancel. It stores a change only while the song is at `docBase_`; after an edit
  it skips the change without a word. `keepAnswerNow` (MG-4103) already stores on `runBase_` in that case, but only during a run.
- Decision: `persist()` uses the same rule. The version is `runBase_`, now also renewed at an approval (when `docBase_` moves).
- Alternative: storing on the newest version. Rejected: the change was made for another song state, and an approval would then
  overwrite the person's edit instead of being refused as outdated.

## R2. What counts as "a save of the song"?

- Finding: `StudioDocument::saveStateChanged` is emitted after every store, retry, checkpoint and draft save; `saveView().state` says
  whether it went well.
- Decision: try again when the signal comes and the state is Saved. The call is queued: the signal comes from inside the save.
- Loop: `persist()` itself emits the signal. A flag set during the try drops these, so a change that is refused for a reason of
  its own is tried once per save of the song.
- Alternative: a timer. Rejected: each try with a locked file waits for the store's time limit on the window's thread.

## R3. The closing question

- Finding: MG-3939 asks at the top of `closeEvent`, per AI window. Branch feat/mg-4260-3939-one-answer-rule gives that question one
  text: title "The AI's answer isn't saved", buttons "Save as a file...", "Discard the answer", "Go back" (default, Escape).
- Decision: the same title, the same two buttons without the file, the same place in `closeEvent`. No shared code yet, because the two
  branches are not joined; the helper of that branch can take over the box later (named in the hand-over).

## R4. Which answers

- Finding: with tools off the changes are computed by the studio's engines while the AI's answer is a comment on them, so the author of
  a change doesn't tell whether a request was paid. The session's count of requests does.
- Decision: a session whose count of requests is above 0.

## R5. The message of MG-4103 when nothing is listed

- Finding: `noteUnsavedAnswer()` says "listed for approval and saved now" whenever nothing is unsaved, also when the answer brought no
  change.
- Decision: a third text for that case.
