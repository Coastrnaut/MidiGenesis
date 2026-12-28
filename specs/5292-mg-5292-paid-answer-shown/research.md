# Research: MG-5292

Read in the code at 35bed319c2; nothing was run.

## Decisions

### D1: the box in each tab, not one window for all
- **Decision**: one `AiAnswerBox` in the Session tab and one in the Compose with AI tab.
- **Rationale**: the message about the failure is there. The AI verbs panel does it the same way, and closing already asks panel by panel.
- **Alternatives considered**: "Kept AI plans" (it already asks at closing, but its words and its button "Make the song from this plan" are
  for Generate > Compose); a new window (a second kind of box, which the order excludes).

### D2: the text of a role's answer includes its tool calls
- **Decision**: words first, then each call's name and input.
- **Rationale**: with tools on, the notes are in the calls. Words alone would often be empty.
- **Alternatives considered**: the bytes of the song's record (`answerBytes`): they hold ids and usage, which the person doesn't need.

### D3: an answer that the run used isn't shown when its changes are listed
- **Decision**: drop it when the run's list has a change of that role.
- **Rationale**: a single request's answer goes on to the run even when its record failed (`sendRecorded`). Its changes are then listed, and
  MG-4399 asks about them at closing. Two questions about one answer would confuse.
- **Alternatives considered**: always show it (two questions); never show a used one (an answer whose changes were all refused is lost).

### D4: the plan service says what no store holds
- **Decision**: `PlanAsk::unstoredText`, set before anything is stored.
- **Rationale**: only the service knows that a continued answer has two parts and that a repair request stores the rejected text.
- **Alternatives considered**: the window keeps the last reply (it would lose the first part, and after Cancel the reply is replaced).

### D5: no new try to store the answer
- **Decision**: out of scope.
- **Rationale**: ruling 497 asks for show, copy, save and ask. A later store needs the turn's record or the plan attempt to be open still.

## Facts

- `durable_tool_loop.cpp` `afterResponse`: read back, then one second write (MG-4708). Both fail: `toolloop.record`, `replyNotRecorded`.
- `toolloop.cpp:124` keeps `unrecordedAnswer` only for `r.ok`; nobody in the product reads it (MG-4708's T028 waited).
- `composer_session.cpp:1798` says "That answer is lost" for every unrecorded answer, also for one whose changes are listed.
- `keepOtherModelAnswer` returns success when the folder is read-only or gone, although nothing was kept.
- `SongSessionPlanner::receive` returns an error from `recordRequest` (repair, continuation) and `storeResult`; `receive` can also throw when
  the song can't be written (`llm_song_plan.h`, comment of MG-4363). `AiSongFlow::onReply` doesn't catch.
- A recorded repair request holds the rejected text as a blob (MG-1980); a recorded continuation doesn't hold the cut-off part.
- A window with a song folder can't attach another one (`doc.ws.attached`), so both tabs keep their song until the studio closes.

## Further places with the same pattern (not built here)

| Place | What happens | Can it happen in the product? |
|---|---|---|
| `src/gui/revision_request_panel.cpp:331` | "The reply could not be stored": the reply is dropped | Not today: nobody sets the panel's sender (`setSender` has no product caller) |
| `src/orchestration/llm_song_plan.cpp`, `receive`, stop codes and failures with text | A cut-off plan that can't be continued, or a part that came before the stream broke, ends as "failed". The song keeps only a hash; the text is dropped although the song can be written | Yes. Paid text; proposed as its own item |
| `src/workspace/durable_tool_loop.cpp`, `afterResponse`, failed reply | A role's reply that failed but brought text (cut off by the stream, refused by the outermost checks) is recorded by its code only | Yes. Same item |
| `src/gui/ai_song_flow.cpp`, `~AiSongFlow`; `MainWindow::closeEvent` | Closing the studio while a plan request runs cancels it without a question; the answer may be charged and never arrives | Yes. The rule of MG-4399 and MG-4443 doesn't cover this flow; proposed as its own item |
| `src/gui/ai_connection.cpp` (`contextReplyFailure`) | A refused or cut-off reply of an AI action | Known: MG-4273 |
| `src/orchestration/context_action…`, `ContextActionDialog` | An action's answer that can't be stored | Covered: MG-4448 |
| `src/gui/mainwindow.cpp`, Generate > Compose | A plan whose file can't be written | Covered: MG-4802 (Kept AI plans, asked at closing) |
| `src/gui/ai_verb_panel.cpp`, `brief_editor.cpp`, both routes | An answer whose file can't be written | Covered: MG-4260, MG-5231, MG-4046 |
| `src/cli/studio/studio_core.cpp` | The command line returns the reply with the error | Covered: MG-4363; no window |
| `src/gui/provider_studio.cpp` | Status check and batch check: 40 characters of a fixed test reply are shown | No musical work; nothing to keep |

Not read: the tools of the MCP server (`src/mcp/studio`), which have no window.
