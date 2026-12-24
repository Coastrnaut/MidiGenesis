# Contract: what the page says after Stop (MG-4316)

| Case | Text (names are examples) |
|---|---|
| stopped | unchanged: "Batch msgbatch_1 was stopped. Answered: a. Cancelled: b, c. Nothing was sent again." |
| stop accepted, still working | "Batch msgbatch_1: the provider accepted the stop and is finishing the requests it had already begun. They may be charged. Press \"Get the batch results\" later." |
| refused | "Batch msgbatch_1 was not stopped: the provider refused it (reason). It may go on and be charged. It stays open." |
| not sent | "Batch msgbatch_1 was not stopped: nothing was sent (the network is set to Offline). It may go on and be charged. It stays open." |
| not known | "Batch msgbatch_1: it is not known whether the stop arrived (no answer in time). It may go on and be charged. It stays open; you can press Stop again." |
| stop accepted at an earlier press | the sentence for "stop accepted, still working", whatever became of the new press |
| stopped, with answers | after the first sentence, for each request: "Claude answered a: \"text\"." or "The request a failed: reason." |
| already ended | "Batch msgbatch_1 had ended before the stop." and then the sentences of Get results |
| account not usable | "Batch msgbatch_1 was not stopped: it was sent with ann@example.org, and that account cannot be used now (reason). Nothing was contacted. It stays open." |
| account not known | one more sentence: "It is not known which account sent this batch; ann@example.org was used." and, if the provider doesn't know the batch: "It may belong to another account." |
| state line of the page, stop accepted | "A batch is with the provider. A stop was accepted on 2026-12-23 14:05; ask for its results." |

Refusals of a request:

| Code | Sentence |
|---|---|
| `budget.cost_unknown_earlier` | "This request was not sent: an earlier request since you opened the studio has no known price, so your cost limit cannot be checked. Remove the cost limit, or close the studio and open it again to start a new count." |
| `budget.cost_unknown` | "This request was not sent: this model has no price in the Provider studio (Cost and budget), so your cost limit cannot be checked." |
| `budget.cost` | unchanged |

The Create page says this sentence. The note of *Generate > Compose* gives the same reason after "provider request stopped (code):" and then the number of requests that were sent.

No text contains a key. The names of accounts appear only in the window, never in a record or a log.
