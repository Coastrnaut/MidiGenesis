# Contract: what the Session tab says when a song with an unfinished AI run is opened (MG-4783)

The wording is a default until the owner has read it.

| Records of the run | Sentence |
|---|---|
| complete, no request left; or an offline run | no sentence; "nothing was sent" as before |
| complete, requests left | "Requests answered: A (charged). Without a saved answer: B (may have been sent and charged)."; "(charged)" only when every model of the run was reached through the Claude API, else "(may have been charged)"; neither when A is 0; without the second sentence when B is 0 |
| not known to be complete, requests left | the same, then "There may be more: not every request was recorded." |
| not known to be complete, none recorded | "The song does not show whether it sent requests: some may have been sent and charged." |
| a model that does not charge, requests recorded | "Requests answered: A. Without a saved answer: B; its model does not charge." |
| a model that does not charge, none recorded | "Requests may have been sent; its model does not charge." |
| can't be read | "Some records of sent requests in this song can't be read (CODE): this run may have sent requests that were charged." |
| the run's own record can't be read (damaged, or of a format that this program does not know) | "The record of an AI run in this song can't be read: requests may have been sent and charged. It can't be resumed." |

RUN is the run's name.

The run record that can't be read stands alone, without the run's name and the texts below; after a restored session, whose line then ends with "opening it sent
nothing.", and after a saved session that can't be read, it follows.

Nothing sent and no Resume (the studio ended during the run): "AI run RUN was interrupted before its first save; nothing was sent. It can't be resumed: REASON.";
after a restored session " AI run RUN was interrupted; it sent nothing. It can't be resumed: REASON." For a run from the brief REASON is then only "a run that was
started from a brief has no Resume". A run of a model that does not charge, started in the Session tab: "a run of a model that does not charge, started in the
Session tab, has no Resume".

Resume while the run's model can't be used: "Not resumed: MODEL can't be used now. The run is kept." and the known line that begins with "Offline:" (one rule and one
text with [MG-4765](../../4765-mg-4765-resume-same-model/contracts/resume-question.md)). Nothing is sent, nothing is made offline and the run's record stays.

No saved session: "AI run RUN was interrupted before its first save." + sentence + HINT or "It can't be resumed: REASON."

HINT: "Choose Resume interrupted run to continue it", then for complete and readable records "; answered requests are not sent again without asking you.", for records not known to be
complete ". Answers that the song does not hold may be asked and paid for again.", and for a model that does not charge only the full stop. The same three
endings follow "The AI run did not finish; choose Resume interrupted run to continue it" and "Choose Resume interrupted run to go on".

Records that can't be read, at the start of a paid run: "Not started: the records of an earlier AI run in this song can't be read (CODE), and that run may have sent
requests that were charged. The file is FILE. Nothing was sent by this start. You can still start offline." CODE is "composer.resume" for the run record.

Not stored: "Not started: the song could not store that this run starts: MESSAGE (CODE). Nothing was sent."; after a decision "The song could not store that the
run goes on (CODE), so nothing more was sent." and the line of a cancelled run.

Restored session: the line ends with "nothing was sent." only for a session made offline without such a sentence, otherwise with "opening it sent
nothing."; then "AI run RUN was interrupted.", with the sentence and HINT or, if it can't be resumed, the reason. A run
that sent nothing: after a session made online "AI run RUN was interrupted; it sent nothing. Choose Resume interrupted run to continue it.", after an offline one
"AI run RUN was interrupted: choose Resume interrupted run to continue it."

Saved session that can't be read: today's line, then "AI run RUN was interrupted." and the sentence, if there is one.
