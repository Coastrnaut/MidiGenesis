# Contract: an answer that nothing can store

## Behaviour

1. The box is `AiAnswerBox`, above the status message of its tab, with the state "couldn't be saved" (MG-5231) and "not used"
   (show, copy, delete). Its words aren't changed.
2. The message and the box come together, after the run or the plan question has ended.
3. `mayDrop(Send)` comes before a new request to a model in that tab: before the consent question, before the brief is saved, before
   anything is recorded, booked or sent.
4. `mayDrop(Close)` comes when the studio closes, before anything is closed; not when Windows ends the session.
   In both cases the tab with the box comes to the front first.
5. The program writes the text nowhere. (With transcripts switched on, the song's encrypted copy with private data removed is made as for every
   exchange.)
6. What the box shows is decided once, when the run or the plan question ends. A deleted answer doesn't come back. When the box becomes empty, the
   part of W1, W1b or W3 that points to it goes, in both tabs.

## Sentences

English texts for the owner's yes. The list with the texts of today beside them is `closeout/words-5292-g15.md`.

| Id | Where and when | Words |
|---|---|---|
| W1 | Session tab; one role | An answer of %1 could not be stored in the song, so nothing more was sent. You can read, copy or save it in the Session tab. It may already have been charged. |
| W1b | the same, more than one | Answers of %1 could not be stored in the song, so nothing more was sent. You can read, copy or save them in the Session tab. They may already have been charged. |
| W1c | Session tab; no text arrived | The outcome of a request for %1 could not be stored in the song, so nothing more was sent. It may already have been charged. |
| W2 | Session tab; the answer's changes are in the list | An answer of %1 could not be recorded in the song, so nothing more was sent. The changes that could be used are in the list. It may already have been charged. |
| W3 | Compose with AI; text arrived | The AI's answer arrived but could not be stored in the song: %1. You can read, copy or save it above. Nothing more is sent, and the request keeps an unknown outcome. |
| W4 | Compose with AI; no text arrived | The outcome of the request could not be stored in the song: %1. Nothing more is sent, and the request keeps an unknown outcome. |
| W5 | in the box, Session tab | This is the answer of %1. (more than one: These are the answers of %1.) |
| W6 | Session tab, when the run can be resumed and an answer is in the box | The AI run did not finish; choose Resume interrupted run to continue it. It asks before that answer is asked for again. |
| W7 | Session tab, and inside the sentence of Compose with AI about a generation that didn't start; Go back at the question before a session | Nothing was sent. The earlier answer is kept in the Session tab. |
| W8 | the box's question, for a model that costs nothing | This answer is only in this window. If you go on, it is lost. |
| W9 | title of the dialog that asks about a turn without an answer in the song (today "Answer lost") | Answer not in the song |
| W10 | a resume that can't ask about such turns | Not resumed: the song holds no answer to %n turn(s) that were sent; decide each one first. |
| P1 | user guide (privacy words) | see the list |

W1, W1b, W1c and W2 stand where today's sentence stands. "<role> was done offline." and the state of the run follow as today. After W1c the
hint about Resume keeps its words of today ("... before the lost part is sent again."); W6 needs an answer in the box.

Used again, unchanged: in Compose with AI, for its own box, "Nothing was sent. The earlier reply is kept above."; "Not closed: an answer of the AI is only in this window.",
and every word of the box and of its question for a paid answer.
