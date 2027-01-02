# Research: MG-4316

**R1. When is a batch stopped?** Decision: when the provider's description says "ended" and names a begun stop. *Source*: platform.claude.com, "Cancel a Message Batch" and "Batch processing", read 2026-12-23: after
the cancel the batch is "canceling", requests in progress may complete, and it may even end without any cancelled request. *Alternative*: trust the answer to the cancel. It is "canceling" in the ordinary case,
so the results are not there yet; closing then loses paid answers (today's fault).

**R2. The answer of the cancel.** Decision: `BatchRoute::cancel` returns one of four outcomes and a reason, formed by the rule that submitting already uses (`claude_batch.cpp`, submit): did it leave the computer, and was there a definite
no. Three test routes implement this function (tests/core_standalone/batch_send_cases.h twice, tests/gui/test_batch_resume.cpp) and are adapted.

**R3. After a stop that failed.** Decision: still ask once for the state. An ended batch is a frequent reason for a refused cancel, and its answers should be shown at once. If the question fails too, the batch stays open.

**R4. A field in the record, or a new state?** Decision: an optional field, written only while a stop is accepted and the batch has not ended. *Alternative*: a new state name. An older program would call the record damaged
and offer no batch any more (`batch_send.cpp`, fromJson: unknown state).

**R5. Where the account is kept.** Decision: the person's settings, as record key and account name; the settings hold the chosen account's name already. *Alternative*: a hash of the address in the record. A short list of
possible addresses undoes such a hash, and the record travels with the song's folder.

**R6. The key of another account.** Decision: the Models panel gives a key source for a named account that reads the key file or the credential store at each request, as `chosenAccountKey` does, without touching the choice. The
consent is for the recipient and the model, not for an account; the grant is checked as today.

**R7. Codes for the unknown cost.** Decision: `budget.cost_unknown_earlier` (an earlier attempt has no price) and `budget.cost_unknown` (this request has none). `budget.cost` stays for a real crossing. The tests that expect `budget.cost`
for an unknown price (tests/unit/test_budget.cpp:120, 288, 298; tests/r6/spend_safety/price_missing_admission_check.cpp:137) are looked at one by one: where the reason is unknown cost, the expected code changes with this feature
and the commit message says so. *Alternative*: look for words in the message. A text is not a contract.

**R8. What helps after an unknown cost?** Today only two things: no cost limit, or closing the window (the count begins anew). The message says both. Computing the earlier request with a price entered later would be possible, since
its tokens are known; it changes booked figures and is left to the lead.
