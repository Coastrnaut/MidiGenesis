# Research: Regenerate, Vary and Revise reach the connected model

Read in the code on 2026-12-23, on `fix/studio-kept-answers` 64689f4ae7. The windows of the integration branch (`ec9d1c536a`) and of `integ/gate-2` were compared by search: they have
the same callers.

## 1. The fault

- `src/gui/main.cpp` names its thread with `jobs::registerUiThread()`. `guardedPostJson` (`src/qt/llm.cpp`) refuses on that thread with `net.ui_thread` (MG-547).
- `ContextActionDialog::createCandidates` calls `ContextActionService::create` on that thread, which calls `StudioAiConnection::contextReply`, which calls `send`.
- The tests of these actions don't name the thread, or put a stand-in in place of the transport. Neither meets the refusal.
- The proof: `actionsReachTheModel`, with two controls in the same program. Its result is noted at T002 in tasks.md.

## 2. Every place that sends through the guarded transport

| Place | Where it sends | Same fault |
|---|---|---|
| Regenerate, Vary, Revise (`ai_connection.cpp`, `contextReply`) | the window's thread | **yes** |
| "Compose with AI" (`ai_song_flow.cpp`) | a worker (`QtConcurrent`) | no |
| Generate > Compose with Claude or a local model (`mainwindow.cpp`) | a job | no |
| Composer session and its roles (`composer_session.cpp`) | a worker | no |
| AI windows: AI verbs, New song (`ai_verb_panel.cpp`), brief (`brief_editor.cpp`) | a worker | no |
| Models, Test connection (`panels.cpp`) | a worker (`runOffUiThread`) | no |
| Provider studio: check, batch send, collect, cancel (`provider_studio.cpp`) | a worker (`runOffUiThread`) | no |
| Originality check with a local model (`originality_panel.cpp`) | a worker (`runOffUiThread`) | no |
| Connect Claude, key test, Retry (`connect_claude_dialog.cpp`, `ai_settings_page.cpp`, `ai_connection_wiring.cpp`) | a worker | no |
| Search for a local model (`local_detect.cpp`) | a worker | no |
| Album loop (`album_loop_panel.cpp`) | works offline, on its own thread | no |
| Song factory, batch window (`factory_run_page.cpp`, `factory_ask_view.cpp`) | a worker; Claude Code, not this transport | no |
| Revision request (`revision_request_panel.cpp`) | a worker; nothing connects it to an AI | no |

## 3. Decisions

- **Only the send leaves the window's thread.**
  - Rationale: the action's records and answers are written through the song's connection, which belongs to the window's thread, and other panels read them there. `runOffUiThread` is the
    studio's way for this.
  - Alternatives considered: the whole of `create` on a worker with a connection of its own: the store's listeners would run on the worker, and two connections would write one action.
    Splitting `create` into a part before and a part after the request: cleaner for the caller, but it moves about 150 lines that MG-4036 changes on the integration branch.
- **Keys and clicks are handled while the window's thread waits.**
  - Rationale: Cancel must work, and an answer can take minutes. The song can't go away meanwhile: a window keeps one song folder for its life (`doc.ws.attached`), and it doesn't close while
    an action runs.
  - Consequence: when the person opens a question or a menu of another window during the wait, the answer is stored when that is closed. It is not lost, and it is stored before anything else
    is sent. A second action would wait in the same way, so FR-007 refuses it.
  - Alternatives considered: a modal window: the studio's own close button would do nothing, so closing could not ask.
- **One request at a time on the shared chain.**
  - Finding: the actions and "Compose with AI" share one provider chain, so that the limits count both. The chain's budget layer keeps its attempts in a plain list, and `cancel()` sets one flag
    for the whole chain. While the actions could not send, this did not matter.
  - Decision: `OneAtATime` gives each a turn and keeps their cancels apart.
  - Alternatives considered: a chain for the actions alone, as the AI verbs have: the person's limits would count twice. Refusing one while the other runs: the person would have to try again.
- **Cancel keeps an answer that has arrived.** It is paid for; storing it costs nothing, and Approvals still asks.
- **Closing uses MG-4399's words.** MG-4441 (branch `feat/mg-4434-close-keeps-the-song`) makes them the rule for every paid request. Its table says "as today" for these actions, because they
  could not send. After this feature that row says "asks".

- **The network switched off between two alternatives** needs no new code: the chain judges each request by the stored network settings (MG-4227) and refuses the next one before it is sent.
  A test shows it.

## 4. Merging with MG-4441

Both change `MainWindow::mayStopSessionRequest`. MG-4441 replaces its condition by a list of places. An action window belongs in that list: `requestRuns()`, `paidRequestRuns()`,
`stopForClosing()`, and `requestEnded(allStored)` as its end. The second look of MG-4441 (its FR-006) then covers the actions too.
