# Research: MG-4307

**R1. Where is the last song decided?** Read: `factory_run.cpp:1540` asks the mode only if `next < work.size()`. Decision: ask it whenever no other ending is set, and hand the number of songs left to the text. *Why not a new code for "all sent"?*
The page, `factory status` and the Resume button already know a pause by the code of the mode (`networkHolds`). A new code would need all of them.

**R2. Paused or done?** Decision: paused. The page then offers Resume, and a second run of the same folder finds nothing to send (`gate`: `next >= work.size()`) and ends as "done" without a reading. *Alternative*: "done" with a note. It is as true, but the
ledger row asks for the mode as the reason, and a missing usage figure should not look like a finished settlement.

**R3. The stopped last song.** `factory_run.cpp:1485-1488` writes one text for all cases. Decision: the same number of songs left chooses the half sentence.

**R4. Several workers.** The ending is formed under the lock of the run. The first of two last songs sets the pause, the second finds an ending and leaves it.

**R5. How does the budget layer learn the mode?** Decision: an optional function that returns the refusal, or nothing; set by the shared factory from the same source of current settings that the transport asks, judged for the address of this chain.
Not set (tests, command line without a stored mode): today's answer. *Alternative*: let the wait end and the next request be refused by the transport. That would try to send after a cancel; the order "cancelled means no request" is worth more.

**R6. Kind of the answer.** `failedBeforeSending` treats Offline and a refused address as not sent when there is no HTTP status; the answer therefore has none, and the attempt is booked as "not sent", as the cancelled one is today.

**R7. Can this wait happen in the studio?** Read: no. `ai_connection.cpp:344`, `studioprefs.cpp:295`, `provider_studio.cpp:1276` and `provider_factory.cpp:312` set 0 repeats, and nothing in `src` sets a pace. The test therefore builds its chain with the
shared factory and one repeat allowed, as `retryRefusedAfterOffline` does (tests/gui/test_studio_chain_live_network.cpp:425). That test stores the mode without a cancel, so the wait ends in its time and the transport refuses; the new test adds the cancel.

**R8. `s5a` while it runs.** `callLocalModel` (src/cli_ws/studio_host.cpp:661) serves both critique commands and gives the live source to the chain. Case 8 of critique_local_ws_check.cpp is the pattern: a request that had left ends as exit 10,
`studio.provider.failed`, with `net.offline` in the text.
