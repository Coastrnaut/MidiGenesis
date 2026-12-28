# Research: MG-4749

All from the code at integ/rolling 9c3edf840f. No outside source was needed.

## R1 Where every request passes

- Decision: `RunProviderGate` (MG-832) stays the outermost layer of the run's provider and asks the send gate in `send`.
- Rationale: roles, tool turns and repairs all call the provider given in `SessionConfig`.
- Exception found: the budget layer repeats a rate-limited request inside one `send` (src/ai/keys/budget.cpp, `sendOnce`). The request
  therefore carries an optional `askToSend` question, asked before a repeat and after the pace wait. It is never serialised or hashed, like `content` and `role`.
- Alternatives: moving the gate inside the chain (the chain is built by others and shared by several senders).

## R2 Hold or restart on Pause

- Decision: hold the run's thread at the gate.
- Rationale: a run without tools has no records to go on from. A run with tools could be cancelled and resumed, but the person would have
  to go to another tab for it.

## R3 The durable tool loop records "sent" before the provider is called

- Decision: `ToolLoopOptions::mayTakeTurn`, asked before the journal's `beforeSend`.
- Rationale: a program killed while paused would otherwise leave a turn that looks sent, and the person would be asked about a charge that
  never happened.

## R4 What the stored check reads

- Decision: the session row and the session's pause and cancel events, not `SessionService::load`.
- Rationale: that is all the check needs, and a damaged task graph must not decide about money. The row or the events cannot be read: stop.
- The two existing gates (`PauseControl::admit`, `SessionCanceller::admit`) need the writing services and give the same codes. The new
  reader reuses their event names and codes.

## R5 Which thread reads

- Decision: open the song file read-only per check on the run's own thread.
- Rationale: SQLite connections in this project belong to one thread, and a run may go on on another pool thread after the plan decision.

## R6 The bar's session

- Decision: the bar listens to `ComposerSessionService::updated` and shows the run's session while a run is going.
- Rationale: one signal already covers start, end, decisions and stops.
- Alternatives: rebuild the tab on every start (loses focus and text).

## R7 Pause needs a recorded start

- Fact: `SessionControls::pause` refuses while no run start is recorded, and approving an AI plan records none.
- Decision: the bar records the start (the existing Start control) right before the pause of a run that is going.
- Alternatives: record it at every plan approval. Rejected: nothing records the end, so the tab would say "Running." for good.

## R9 A request that waits for its turn (J4749, point 1)

- Fact: Compose with AI and the AI actions share one provider chain. `OneAtATime::send` (src/gui/ai_connection.cpp, MG-4443) waits for the
  turn after the run's gate said yes.
- Decision: the request carries the question; the connection asks it once the turn is taken. While paused it gives the turn back.
- Alternatives: only asking earlier (the race stays), or holding the turn while paused (blocks the person's other AI actions).

## R10 Single requests of a run that can be resumed (J4749, point 3)

- Fact: only tool loops were recorded. A role without tools sent its request again on resume.
- Decision: such a request runs as a loop of one turn without tools, on the same task, with the same rules for a lost answer.
- Alternatives: keeping proposals only (the request would still be sent again), or a second journal.

## R11 Leaving the song (J4749b, sweep U)

- Fact: with a song folder open, Open project, New and Import MIDI store the other song as a new version of the same branch and emit only
  `songLoaded`. A branch switch emits only `changed`. A second folder cannot be attached to the same window.
- Decision: the signals stop the run at once; the question before each request is the barrier that does not depend on them.
- Fact: every save of the session wrote on the branch shown, or did nothing on another one. `saveResumeRecord` did not look at all.
- Decision: write on the run's own branch, through a second checkpoint writer for that branch.
- Alternatives: keeping late answers in memory until the person goes back (lost when the studio closes).

## R12 A place for each paid answer (ruling 300)

- Fact: `planSongDag` makes tasks for eight roles only. The AI song flow also runs the music theorist, the transition specialist and others.
  Their loops ran in memory, so a paid answer was not recorded. This happened in the real flow. A run of the Session tab had no session at all.
- Decision: the tasks are made before the consent question; the runner and the gate refuse a paid request that has no record.
- Alternatives: recording on another role's task (the question about a lost answer would name the wrong role), or refusing the role only
  (the song would silently lack its work).
- Not chosen: a session per Session tab run. The list of sessions would grow with every run.

## R13 Changed locks (answer on Resume)

- Decision: the record keeps the names of the locks and the hash of the music without them, so the text needs no old version of the song.

## R8 Same fault elsewhere

- `AiSongFlow::cancel` during the plan request: an invalid answer that arrives all the same starts the paid repair. Fixed here (small).
- Other senders: see R14; each has its own stop flag that is read before the next send.

## Facts at the copy's commit (integ/rolling 9c3edf840f, read 2026-12-25)

- `SessionControls::cancel` fires its own signal (src/orchestration/session_controls.cpp:264). No product code or test connects anything to
  `SessionControls::signal()`. The run listens to the composer session's own signal (src/gui/composer_session.cpp:268-271, 500, 755).
- The two gates that read the stored status before new work, `PauseControl::admit` and `SessionCanceller::admit`, are called by no product
  code that sends.
- Pause is also shown as not available during an AI song run: approving the plan does not record a run start, so the reason shown is "the
  run has not been started", and Start is offered while the run is already sending.
- Run controls choose their session once, when the tab is built (src/gui/studio_shell.cpp:1457).
- `ComposerSessionService::resumeInfo` reads the run's own record and its tool loops, not the session status.
- A run started in the Session tab after an AI song run keeps writing to the AI song run's session (`durableSession_` is never cleared).
- MG-4486 has a ledger row (state pending) and no spec folder on any branch.

## R14 Every place that starts paid requests, and what stops it (T022)

Read in the code on 26 Dec 2026; the first two rows are also run by the tests of this feature. "Close" is closing the window.

| Place | Its stop button | Close | Another song or branch | Another account |
|---|---|---|---|---|
| Composer run: Session tab, new, after Approve or Reject, and Resume | Cancel in the Session tab; Cancel run, Pause and Save & close in Run controls | the run stops, the window waits for its end and stores its answers | the run stops; a paused run waits when only the branch changes | the next request uses the chosen account |
| Composer run started by the AI song flow | the same, and Cancel step on the flow's page | the same | the same | the same |
| Plan request of the AI song flow | Cancel step; no repair follows | the request is cancelled and waited for | goes on; it plans a new song | a request under way keeps its account |
| Actions on a selection, variants | Cancel request in the action's window; no further alternative is asked for | asks first, in the action's window | not possible: the action's window is modal | the same |
| AI verb panel | Cancel the send | asks first; then the request is cancelled and waited for | a request under way goes on and is kept with its own song; a preview is retired | the same |
| Brief editor's own send (Proof E) | Stop the send | asks first, as the verb panel | as the verb panel | the same |
| Generate > Compose | Cancel in the Jobs panel | running jobs are cancelled and waited for | goes on; it makes a new song | the same |
| Test connection, status check | none: one short request, the window waits for its answer | not possible while it waits | not possible while it waits | the same |
| Provider batch | Stop at the batch | the batch goes on at the provider; its record is in the song | the same | the same |
| Factory Run page | Stop; the sends already started end first | asks: stop the run and close? | its songs are its own | not used: Claude Code |
