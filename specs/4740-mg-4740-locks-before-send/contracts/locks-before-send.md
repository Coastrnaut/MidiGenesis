# Contract: locks before a send (MG-4740)

## The function

`std::string lockInTheWayOfSend(const Composition& song, const SendReach& reach)` in `midigenesis/workspace/lock_send_check.h`.

- `""`: a change in reach could be stored, or there is nothing to try. The request may go out.
- Otherwise a sentence without a full stop at its end: what is locked (`orch::lockedMusicText`, only locks that touch the reach, never the person's
  reason of a region lock) and how to go on.
- It changes nothing, stores nothing and contacts nobody. It asks `checkLockRule` and holds no rule of its own.

## The last question

`StructuredRequest::lastCheck` (MG-4749) carries the lock question with the request. Every layer that waits asks it after its wait: the one-at-a-time turn, the rate limit,
the pause. The AI verbs and Write carry it as `VerbRequest::lastCheck`; the transports ask it after their own questions (what goes out, usage, permission). It runs
on the request's thread and reads the song in the window's thread (`inWindowThread`), with waiting edits stored first. It may be asked several times for one request, changes no
song and sends nothing. The order is stop, pause, lock.

Every provider chain asks it once more in its innermost layer, right before the connection or the program (MG-4749, FR-024). A send through Claude Code
carries it in `CliSendPreview::lastCheck`: it is asked at the press, and again in the thread of the send after the guard and before the program starts and the call is counted.
The preview window answers "closed" for it once the window is going away.

Each window's reach travels with its request; the bytes of the request do not change.

## Records

A refusal by the last question ends as `not_sent`: the attempt of Write and of its repair in the song's events, and the plan request as MG-4749 records it. No sum counts it
as a sent request. The Claude API route asks before its reservation and its call record; a refusal after the reservation gives the money back.

## Codes

| Code | Where |
|---|---|
| `proof_e.locked` | start of a run, AI brief, Write; the run's code after a repair that was not sent |
| `ai.verb.locked` | Create, Section edit, Global change |
| `ai.verb.not_stored`, `proof_e.not_stored` | the newest edits could not be stored right before the send; nothing was sent |
| `proof_e.closed` | the window was closed before the send |
| `plan.locked` | a plan request of the AI song page that was recorded and then not sent; also a reason of the kept first answer when its repair was not sent |
| `session.locked` | a request of a composer session whose region locks cannot be read |
| `ctx.locked` | the contextual preview and each request of an action (the code already exists for "every track in the target is locked") |

## Wording (new; for the owner)

1. Whole song: "a new song cannot take the place of this one, because this song holds locked music: {locks}. Unlock it and ask again, or make the new song in a
   song folder of its own"
2. A part: "everything this request may change is locked: {locks}. Unlock it and ask again, or choose other tracks or bars"
3. Write, repair: "The repair request was not sent: {1}."
4. AI song page, repair: "The model's plan was not valid, and it was not asked again: a plan from this brief cannot keep what is locked in this song: {locks}.
   Unlock it and ask again, or make the new song in a song folder of its own."

5. AI verbs and Write, at the last question: "Nothing was sent ({code}): {reason}"
6. AI song page, the rest of a cut-off plan: "The model's plan was not complete, and the rest was not asked for: a plan from this brief cannot keep what is locked in this song:
   {locks}. Unlock it and ask again, or make the new song in a song folder of its own."
7. Reason in Show refused plan: "the repair request was not sent: {locks}"

"Nothing was sent" is never part of the text of a repair.

## Sending routes

"Song change" says whether the answer is meant to change an open song.

| Route | Where it sends | Song change | Lock check before the send |
|---|---|---|---|
| Write: AI brief | `src/gui/brief_editor.cpp` through `sentence_song.cpp` sendOnce | yes | this feature: preview, send and last question |
| Write | the same | yes | this feature: preview, send and last question |
| Write: repair | the same, repair step | yes | this feature: before each request and last question |
| Create | `src/gui/ai_verb_panel.cpp` confirmSend | yes | this feature: preview, send and last question |
| Section edit, Global change | the same | yes | this feature: preview, send and last question |
| Ask | the same | no | not needed |
| Vary, Regenerate, Revise through a provider | `src/gui/ai_connection.cpp` contextReply | yes | this feature: preview, each request and last question |
| AI song page: plan | `src/gui/ai_song_flow.cpp` askForPlan | yes | MG-4043; last question: this feature |
| AI song page: retry | the same, retryPlanStep | yes | MG-1316, the same check; last question: this feature |
| AI song page: repair | the same, onReply | yes | this feature, with the last question |
| Composer session: roles | `src/gui/composer_session.cpp` | yes | plan level by MG-4043; unreadable region locks at each request by this feature; each role by MG-4357 (open) |
| Generate > Compose with Claude or a local model | `src/gui/mainwindow.cpp` composeWithProvider, composeWithLocalLlm | yes | none before the send yet: MG-4883 closes it. Until then the composed song is kept when the locks refuse it, and "Use the composed song" puts it in place after the unlock (MG-3935) |
| Provider studio: connection check | `src/gui/provider_studio.cpp` | no | not needed |
| MCP role runs and `full_song` | `src/mcp/studio/studio_roles.cpp`, `src/mcp/tools/song_workspace_tools.cpp` | yes, on a draft | not needed: mock, replay and the offline engines only |
| `generatePhraseWithModel`, `requestPlan` (library) | `src/ai/ai.cpp` | yes | no studio, command or MCP route calls the first; Compose with a local model uses the second |
| `studio` factory, MCP and window batches | `src/ai/factory` | no, new songs | not needed |
| `studio song`, `studio provider`, `studio album` | `src/cli/studio/studio_provider.cpp` dispatchProvider | `studio song`: a plan on a draft | not needed: the studio command line has only the classes offline, mock and replay; no paid request can leave it |
