# Contract: what the AI panel does with an answer

## Texts of the panel

| When | Text |
|---|---|
| remarks, answer usable | `Remarks (the result can be applied):`, then one line for each |
| remarks beside errors | `Other remarks:`, then one line for each |
| filled drum row | `line N: the drum row stops inside a bar: S steps, bars here have B; filled with R rests to K bars   [excerpt]` (MG-4253) |
| the call failed, was cut at the output limit or was refused by the connection's checks | `The AI call did not complete (CODE): REASON. The song is unchanged; nothing is resent.`; the words that arrived are in the box, never in the record |
| refused by a rule | `The reply was refused (CODE): REASON. The song is unchanged.` |
| not stored | `This answer is only in this window. If the window closes, the program stops or the power fails, it is lost. Save it as a file to keep it.` |
| Claude Code, stored | `The full reply is saved in FILE.`; for an answer that was not used also `You can show or copy it below.` (MG-3939) |
| any refusal | the reason, then the line above that applies (in the status line) |
| saved by the person | `You saved the answer in FILE.` |
| encrypted copy kept | `An encrypted copy is in this song's transcripts.` |
| encrypted copy not kept | `No encrypted copy was kept. Transcripts are on for this song; Tools > Transcripts says whether this computer can encrypt.` |
| before sending, a copy will be kept (open song's AI verbs, new-song window, both brief parts) | `Transcripts are on for the open song "NAME": an encrypted copy of what you send and of the answer will be kept in that song.` |
| the same, after the answer | `An encrypted copy is in the transcripts of the open song "NAME".` or `No encrypted copy was kept in the open song "NAME".` |
| that changed since the preview | `Nothing was sent: whether the open song keeps a copy has changed since this preview. Read the lines above Send again, then press Send.` |
| another song was opened since the preview | `route.api.retired`: `the AI settings or the open song changed after this preview was made; nothing was sent; prepare the change again` |
| above Save, personal data found | `This answer holds e-mail addresses, file paths or keys (e-mail addresses: N, file paths: N, keys or passwords: N). A file that you save will hold them too.` (only the kinds that were found) |
| above Save, none found | `No e-mail address, file path or key was found in this answer.` |
| brief part, the song is on a draft line | `The AI's song is stored on the draft line LINE of the open song. A portable archive of the song holds it too.` (after the reason, in the result, and after `Discarded. The main line is unchanged.`) |
| brief part, that song can't be applied | `The song cannot be applied (CODE). It is not resent; Write again for a new run.` |
| the same, no file holds the answer | `The song of this answer is the draft line LINE of the open song. The full text of the answer is only in this window. If the window closes, the program stops or the power fails, the text is lost. Save it as a file to keep it.` |
| Claude Code, whole when the person stopped the request, not saved | verbs: `Cancelled. Nothing was written and nothing will be resent. The answer had arrived whole, but it could not be saved on this computer.`; brief part: `The reply could not be saved.`; then the line "not stored" |
| new-song window, stored, something else is open | `The song is stored in FOLDER. This window stays open because of another answer or request of the AI.` |
| new-song window, not stored | `The new song was not stored: REASON`, then the line "not stored" |
| closing after "stop" | `This window closes when the AI request has stopped.`; studio: `The studio closes when the AI request has stopped.` |
| Create on the first page while a request runs | `The AI is still working on the request before this one. Nothing new was prepared; its answer comes into the AI panel.` |
| the AI settings were changed while a request runs that may finish | `The AI settings have changed. This request finishes under the settings it was sent with; the new ones count from the next request.` |
| brief part, Apply refused as out of date | `Apply refused (candidate.stale): REASON. The main line is unchanged.`, then the line that says where the answer is |
| the stream broke | the line "the call failed", with the part that came in the box |
| save failed | `The answer was not saved: REASON. It is still here.` |

## The question

Title `The AI's answer isn't saved`. Text: `This answer was paid for and is only in this window. If you go on, it is lost.`, then the line about personal data. Buttons:
`Save as a file...`, `Discard the answer`, `Go back` (default, Escape and the window's X).

If the answer's song is on a draft line, the text is: `The full text of this answer was paid for and is only in this window. If you go on, it
is lost. Its song stays on the draft line LINE.`

## The question while a paid request runs

Title `The AI is still working`. Text: `A paid request to the AI is still running. If you stop it, it may be charged all the same, and its
answer may not arrive. You will be asked about every answer that has arrived.` Buttons: `Stop the request and close`, `Keep the window open`
(default, Escape and the window's X).

## Names of the controls

`aiVerbReplyText`, `aiVerbReplyPlace`, `aiVerbReplyShow`, `aiVerbReplyCopy`, `aiVerbReplyDelete` (names of MG-3939), `aiAnswerPrivate`, `aiAnswerSave`,
`aiAnswerDropBox`, `aiRequestRunsBox`, `aiVerbCopyNotice`, `proofECopyNotice`. Each has a name for screen readers and is in the tab order after Apply
and Cancel.

## Files

- Save suggests `ai-answer-CALL.txt` in the person's documents folder. The file holds the bytes of the answer, nothing more.
- The Claude Code route's file and its place don't change.
- The API route's records don't get any text of the answer.

## Codes

Outcome kinds and codes of a call stay: `applied`, `cancelled`, `refused`, `declined`, `answered`, and the present refusal codes. A cut-off
new song without its markers was `declined`; it is now `refused` with `ai.verb.unreadable`.
