# Contract: what the page says after Stop (MG-4316)

| Case | Text (names are examples) |
|---|---|
| stopped | unchanged: "Batch msgbatch_1 was stopped. Answered: a. Cancelled: b, c. Nothing was sent again."; after the cancelled names MG-2354 says when their highest possible cost stays booked |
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

Refusals of a request (2026-12-31, FR-013): main says them since MG-4735, in one sentence for every page, with the limit, the
reason and the place of the limit, and with the code `budget.cost`. This feature adds no code and no second sentence:

| Reason | Sentence of main (`limitReachedText`) |
|---|---|
| an earlier request has no price | "your cost limit of 5 USD cannot be checked: an earlier request has no known price; nothing was sent. Remove the limit in <place>" |
| this model has no price | "your cost limit of 5 USD cannot be checked: this model has no price; nothing was sent. The limit is set in <place>" |

No text contains a key. The names of accounts appear only in the window, never in a record or a log.
