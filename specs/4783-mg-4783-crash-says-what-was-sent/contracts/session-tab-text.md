# Contract: what the Session tab says when a song with an unfinished AI run is opened (MG-4783)

The wording is a default until the owner has read it.

| Records of the run | Sentence |
|---|---|
| complete, no request left; or an offline run | no sentence; "nothing was sent" as before |
| complete, requests left | "Requests answered: A. Without a saved answer: B; these may have been sent and charged." |
| not known to be complete, requests left | the same, then "There may be more: not every request was recorded." |
| not known to be complete, none recorded | "The song does not show whether it sent requests: some may have been sent and charged." |
| a model that does not charge, requests recorded | "Requests answered: A. Sent without a saved answer: B; its model does not charge." |
| a model that does not charge, none recorded | "Requests may have been sent; its model does not charge." |
| can't be read | "Its records of sent requests can't be read (CODE): requests may have been sent and charged." |

RUN is the run's name.

No saved session: "AI run RUN was interrupted before its first save." + sentence + "Choose Resume interrupted run to continue it; answered requests are not
sent again." or "It can't be resumed: REASON."

Restored session: the line ends with "nothing was sent." only for a session made offline without such a sentence, otherwise with "opening it sent
nothing."; then the existing resume hint, or "AI run RUN was interrupted.", with the sentence and, if it can't be resumed, the reason.

Saved session that can't be read: today's line, then "AI run RUN was interrupted." and the sentence, if there is one.
