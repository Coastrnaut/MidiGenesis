# Contract: texts

Approved by the owner on 2026-12-27, word for word. `{N}` is a number, `{model}` a name.

| Entry | When | Words |
|---|---|---|
| 11 | AI song page: the history of requests is full | Nothing was asked. The brief is saved as a draft, but the history is full ({N} entries): delete entries you no longer need, then ask again. |
| 14 | Sentence window, brief or Write: Stop after the request had left | Cancelled. The request had already been sent, so it may still be charged. It is never sent again. Press "Close the open send" when you have checked it. |
| 15 | The same window: Stop before anything left | Stopped before anything was sent. The song is unchanged. |
| 17, one | "Close the open send" | Closed 1 send whose outcome is not known. It had already been sent, so it may still be charged. Nothing was sent again; you can start a new run. |
| 17, several | the same | Closed {N} sends whose outcome is not known. They had already been sent, so they may still be charged. Nothing was sent again; you can start a new run. |
| 31 | Cost record: a model without a price | cost unknown: no price for {model}, which answered; worst case counted; {how the estimate was made} |
| 31 | Cost record: no model named | cost unknown: the answer named no model; worst case counted; {how the estimate was made} |

## Made from them (not in the owner's list as such)

| Case | Words |
|---|---|
| 14 after a call with a number | {the call's note, which names the charge} Cancelled. It is never sent again. Press "Close the open send" when you have checked it. |
| 14 when a reply had arrived | entry 14, then today's sentence about where the reply is |
| 17 when it isn't known that a request had left | the second sentence is left out |
| 17 for several, of which only some had left | the second sentence is today's: A request had already been sent, so it may still be charged. |
| 17 for several: "so they may still be charged. Nothing was sent again; you can start a new run." | the list ends with "They had already been sent, ..." |

## Unchanged

The codes `composer.history.full`, `proof_e.send_cancelled`, `ai.verb.stopped` and `uncertain_closed`; the last one is no longer shown in the window. Any other reason why the brief can't be
listed; a stop by a setting; a send with no known outcome; entries 13, 16 and 18; "usage not reported; worst case charged".
