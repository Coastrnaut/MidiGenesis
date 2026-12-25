# Contract: locks before a send (MG-4740)

## The function

`std::string lockInTheWayOfSend(const Composition& song, const SendReach& reach)` in `midigenesis/workspace/lock_send_check.h`.

- `""`: a change in reach could be stored, or there is nothing to try. The request may go out.
- Otherwise a sentence without a full stop at its end: what is locked (`orch::lockedMusicText`, only locks that touch the reach, never the person's
  reason of a region lock) and how to go on.
- It changes nothing, stores nothing and contacts nobody. It asks `checkLockRule` and holds no rule of its own.

## Codes

| Code | Where |
|---|---|
| `proof_e.locked` | start of a run, AI brief, Write; the run's code after a repair that was not sent |
| `ai.verb.locked` | Create, Section edit, Global change |
| `ctx.locked` | the contextual preview and each request of an action (the code already exists for "every track in the target is locked") |

## Wording (new; for the owner)

1. Whole song: "a new song cannot take the place of this one, because this song holds locked music: {locks}. Unlock it and ask again, or make the new song in a
   song folder of its own"
2. A part: "everything this request may change is locked: {locks}. Unlock it and ask again, or choose other tracks or bars"
3. Write, repair: "The repair request was not sent: {1}."
4. AI song page, repair: "The model's plan was not valid, and it was not asked again: a plan from this brief cannot keep what is locked in this song: {locks}.
   Unlock it and ask again, or make the new song in a song folder of its own."

## Sending routes

"Song change" says whether the answer is meant to change an open song.

| Route | Where it sends | Song change | Lock check before the send |
|---|---|---|---|
| Write: AI brief | `src/gui/brief_editor.cpp` through `sentence_song.cpp` sendOnce | yes | this feature: preview and send |
| Write | the same | yes | this feature: preview and send |
| Write: repair | the same, repair step | yes | this feature: before each request |
| Create | `src/gui/ai_verb_panel.cpp` confirmSend | yes | this feature: preview and send |
| Section edit, Global change | the same | yes | this feature: preview and send |
| Ask | the same | no | not needed |
| Vary, Regenerate, Revise through a provider | `src/gui/ai_connection.cpp` contextReply | yes | this feature: preview and each request |
| AI song page: plan | `src/gui/ai_song_flow.cpp` askForPlan | yes | MG-4043 |
| AI song page: retry | the same, retryPlanStep | yes | MG-1316, the same check |
| AI song page: repair | the same, onReply | yes | this feature |
| Composer session: roles | `src/gui/composer_session.cpp` | yes | plan level by MG-4043; each role by MG-4357 (open) |
| Generate > Compose with Claude or a local model | `src/gui/mainwindow.cpp` composeWithProvider, composeWithLocalLlm | yes | none before the send. The composed song is kept when the locks refuse it, and "Use the composed song" puts it in place after the unlock (MG-3935). Left as it is; reported |
| Provider studio: connection check | `src/gui/provider_studio.cpp` | no | not needed |
| MCP role runs and `full_song` | `src/mcp/studio/studio_roles.cpp`, `src/mcp/tools/song_workspace_tools.cpp` | yes, on a draft | not needed: mock, replay and the offline engines only |
| `generatePhraseWithModel`, `requestPlan` (library) | `src/ai/ai.cpp` | yes | no studio, command or MCP route calls the first; Compose with a local model uses the second |
| `studio` factory, MCP and window batches | `src/ai/factory` | no, new songs | not needed |
| `studio song`, `studio provider`, `studio album` | `src/cli/studio/studio_provider.cpp` dispatchProvider | `studio song`: a plan on a draft | not needed: the studio command line has only the classes offline, mock and replay; no paid request can leave it |
