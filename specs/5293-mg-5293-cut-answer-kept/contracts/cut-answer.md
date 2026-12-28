# Contract: an answer that came and can't be used

## Behaviour

1. The outcome, its code, the counts and the charges stay as today.
2. A plan's text is saved together with the outcome, before anything is shown.
3. "Show refused plan" is there for a failed attempt with a kept text. "Check again" sends nothing.
4. The box follows MG-5292's contract: where it is, its question before a new request and before closing, and that the program writes its text nowhere.
5. The command line's results and records don't change.
6. After a failed or unusable repair the box has only U9 and, when it fits, U7 or U8. U6 stands only when the beginning of this same answer is the kept text.
7. U7 is for a real safety check only: `response.injection`, `response.encoding`, `response.oversized`, `response.unexpected_tool`, `response.tool_input`, and a
   part that the checks refused. An answer that is no whole JSON because it was cut off (`response.malformed_json`) has no such note.
8. When the kept text is a first reply without a plan, U1 and U5 are shown, not U4 and U5b. Two replies without a plan: the second is kept, the first is in
   the box, without U9.
9. A role's box names the role (W5 of MG-5292, U14 for more than one), then U7 or U8 when they fit an answer in it.
10. When the song holds only some of the texts in the Session tab, the box says of all of them that they are only in this window. That is the safe side.

## Sentences

English texts for the owner's yes, listed with the texts of today in `closeout/words-5292-g15.md` under MG-5293. U1 is in use today.

| Id | Where and when | Words |
|---|---|---|
| U1 | Compose with AI, after the message about a failed request; the text is kept | Its text is kept in this song: choose Show refused plan to read and repair it locally. |
| U2 | the same, only the beginning is kept | The beginning of its text (64 KiB) is kept in this song: choose Show refused plan. You can read, copy or save all of it above. |
| U3 | the same, nothing is kept | Its text isn't kept in the song. You can read, copy or save it above. |
| U4 | the same, and also after the song is opened again: the repair brought no usable plan; the first plan is kept | The plan that came first is kept in this song: choose Show refused plan to read and repair it locally. |
| U4b | after U4, when something of the second answer came | What came of the second answer is above. |
| U5 | dialog "Show refused plan", a failed attempt | The plan request failed (%1, %2). This is the text that had come. |
| U5a | the dialog's first line for a failed attempt, in place of "The model's plan was refused. ..." | The plan request ended without a usable plan. Its text is kept only in this song (portable archives leave it out). Positions are line:column in the text below. Edit it and choose Check again; nothing is sent to any model. |
| U5b | the same, after a failed repair request | The repair request brought no usable answer (%1, %2). This is the plan that came before it. |
| U5c | the same, the second answer came whole but holds no plan that can be kept | The second answer could not be used as a plan. This is the plan that came before it. The reasons are those of the second answer. |
| U6 | in the box, over 64 KiB | The song keeps the beginning of this answer. |
| U7 | in the box, a safety check refused it | A safety check refused this answer, so the studio doesn't store it. |
| U8 | in the box, a raw reply | The server's reply could not be read as an answer. It is shown as it came. (one that broke off: It is shown as far as it came.) |
| U9 | in the box, after a failed or unusable repair | This is what came of the second answer. |
| U10 | in the box, Session tab, the run's record holds every text in it | The song's record of the run holds this answer, but the studio can show it only here. |
| U11 | the box's question in the case of U10 | The studio can show this answer only in this window. If you go on, it closes here; the song's record of the run still holds it. |
| U12 | Session tab | The answer of %1 could not be used. You can read, copy or save it in the Session tab. |
| U12b | more than one | The answers of %1 could not be used. You can read, copy or save them in the Session tab. |
| U14 | in the box, Session tab, more than one answer; each stands under its role's title | These are the answers of %1. |
| U13 | after the song is opened again, an attempt with a kept text, when neither U13b nor U4 fits | Its text is kept in this song: choose Show refused plan to read and repair it. (in use today for a refused plan) |
| U13b | the same, failed or refused, only the beginning is kept | Only the beginning of its text (64 KiB) is kept in this song: choose Show refused plan to read and repair it. |
| P2 to P5 | guides (privacy words) | see the list |

For a failed attempt without stored reasons the dialog leaves out its line "No reason was stored.".

The part of U2, U3, U4b, U12 and U12b that points to the box goes when the box becomes empty, as in MG-5292.
