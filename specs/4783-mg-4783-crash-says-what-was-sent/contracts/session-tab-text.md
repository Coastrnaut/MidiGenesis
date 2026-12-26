# Contract: what the Session tab says when a song with an unfinished AI run is opened (MG-4783)

The wording is a default until the owner has read it.

| Records of the run | Sentence |
|---|---|
| complete, no request left; or an offline run | no sentence; "nothing was sent" as before |
| complete, requests left | "Requests answered: A (charged). Sent without a saved answer: B (may have been charged)."; without "(charged)" when A is 0, without the second sentence when B is 0 |
| not known to be complete, requests left | the same, then "There may be more: not every request was recorded." |
| not known to be complete, none recorded | "The song does not show whether it sent requests: some may have been sent and charged." |
| a model that does not charge, requests recorded | "Requests answered: A. Sent without a saved answer: B; its model does not charge." |
| a model that does not charge, none recorded | "Requests may have been sent; its model does not charge." |
| can't be read | "Some records of sent requests in this song can't be read (CODE): this run may have sent requests that were charged." |

RUN is the run's name.

No saved session: "AI run RUN was interrupted before its first save." + sentence + HINT or "It can't be resumed: REASON."

HINT: "Choose Resume interrupted run to continue it", then for complete records "; answered requests are not sent again.", for records not known to be
complete ". Answers that the song does not hold may be asked and paid for again.", and for a model that does not charge only the full stop. The same three
endings follow "The AI run did not finish; choose Resume interrupted run to continue it" and "Choose Resume interrupted run to go on".

Not stored: "Not started: the song could not store that this run starts: MESSAGE (CODE). Nothing was sent."; after a decision "The song could not store that the
run goes on (CODE), so nothing more was sent." and the line of a cancelled run.

Restored session: the line ends with "nothing was sent." only for a session made offline without such a sentence, otherwise with "opening it sent
nothing."; then "AI run RUN was interrupted.", with the sentence and HINT or, if it can't be resumed, the reason. A run
that sent nothing after a session made online: "AI run RUN was interrupted; it sent nothing. Choose Resume interrupted run to continue it."

Saved session that can't be read: today's line, then "AI run RUN was interrupted." and the sentence, if there is one.
