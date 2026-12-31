# Research: The paid test client books what the answering model costs

All facts were read in the source at 5ecd1ebe8f. Nothing was run. No page of a service was needed: this feature adds no price and no statement about billing; the statements it rests on are quoted in
[MG-5240's research](../5240-mg-5240-limits-count-enough/research.md).

## R1. One rule for the booking

**Decision**: the paid client's send guard asks the functions that the studio's limits use: `billedModel` and `estimateCost` for a full usage, `worstCaseWith` for a single good count, `keyRingCostWithoutUsage` for an error without usage. Ruling 469 changed the price for two rows (highest known price; the higher price of two models), so the row's choice of price now stands in one shared function, `bookAnswer`, that the key ring and the paid client both ask.

**Why**: the key ring already books this way (MG-4969, MG-5240). A second set of rules is how O1 came about.

**Details**

- The guard has only the price of the asked model today (`Price`, five numbers). It needs a price table with every confirmed Claude price. `driverPrices` gives one price; it will give all three, with the asked model among them. Then the layers above (window limit, key ring) book a known other model exactly instead of at the higher amount.
- One confirmed price holds only up to 100,000 input tokens. The table can't say this. The guard therefore leaves such a model out of the table when the answer reports more input than that; its price then counts as unknown. The key ring's own table keeps it, because a request that long can't be sent to that model; for *another* asked model the key ring would book a long answer
  of the cheap model at the short price. So the ring gets a table without prices that have a limit, unless that model is the asked one.
- The tariff text in the cost records is made from one model's price only (`spendTariffFromPrices(prices, model)`), so a longer table doesn't change its sum. To be proved by the existing tests of the cost records.
- The amount reserved before a request comes from `wireWorstUsd` (400 tokens more than the shared estimate). It stays. So the spend file and the key ring have two slightly different worst cases (FR-002).

**Not chosen**: booking in the guard whatever the key ring booked. Practice runs and runs of the tests have no key ring.

- **Highest known price**: the cost of the answer's counts is worked out at every price of the table, and the highest one counts. No single model has to be the dearest in all four prices.
- **Which table**: the paid client's table holds every confirmed Claude price, so "highest known" is the same in the guard and in the key ring, apart from the model whose price ends at a prompt size.

## R2. What the journal does with an error

Today the journal books 0 when the error's kind is "rate" or "spend limit" and the status is 400 or higher. The closed list is by status and address. **Decision**: 0 only when both say so; otherwise "uncertain", which keeps the worst case. The spend file keeps every refusal at the worst case, and `compareSpendRecords` accepts a 0 in the journal beside it only for these two
kinds. Both are unchanged, so old files stay readable. A single good count above its part is booked as an amount, in both files.

## R3. The lock of the key ring file

**Decision**: one lock per file, by the file's full path, held only while the file is read, changed and written.

- Between programs: `NamedProcessLock` with the name from `recordLockName`, which exists (MG-4774) and gives one name for every spelling of a path.
- Inside one program: that lock lets the same thread in twice on Windows and doesn't keep two threads apart in a sure way everywhere, so a lock of the program's own, one per name, is taken first. Its wait has the same limit.
- Wait: 5 seconds. A step takes milliseconds; the paid client waits 3 seconds for the spend file's lock in the same way, and the wait must cover several programs in a row.
- A program that ends in the middle gives its lock back (the system does it). The write goes to a second file that then takes the place of the first, so the file is whole.

On Windows such a lock holds for one login session only, like the money lock and the lock for one key ring run. That is MG-5254.

**The panel** waits on the thread of the window, at most 2 seconds (the wait that ruling 368 set for the window) and only when another program is stuck. That is rare enough to need no extra thread.

**Not chosen**: a check "changed since I read it" without a lock (two programs can both pass it); one lock for the whole paid run (the person couldn't change a key for hours, and today's `RingRunLock` already keeps two paid runs apart).

## R4. The session works on the file

`KeyRingSession` holds the list in memory and hands the whole list to a "save" function after each change. **Decision**: it gets a file to follow. Then each changing action starts with: take the lock, read the file, compare it with what the session last saw (R5), take over what the file says, change, save. Without a file to follow it works as today; the tests that hand in their own save
function stay as they are.

`preflight` decides on the list that was just read, so a removed key or a lower limit counts from the next request.

## R5. An older copy of the file

What can only grow or stay: the keys (a removed key stays, marked), the mark "removed", the amount spent, the number of change-of-key records. What is reserved changes only through the paid run itself. **Decision**: the comparison looks at these five; at the reserved amount only in a step of the run itself (reserve, book, credit used up), because a person's session may see a run give a reservation back. A limit, the terms, the mark "credit used up" and the active key may change either way: the person can change them.

When the comparison fails, the error is `keyring.ledger_changed`. Nothing is written and the session refuses every further request.

## R6. "Wait and try again"

`PauseResolution` gets the current prices. No screen offers this choice yet; the callers are tests and `offline_fallback.cpp` (which never chooses it). The dearer of the ordinary and the stored-input price counts for all input tokens, as in the paid client's worst case. The old reservation says nothing about how many tokens were to be stored.

`resolve` also forgets the tokens that the conversation already holds (`retainedContextTokens`, MG-2529), so the new reservation passes the token limits too easily. It is one line and the same place: it is repaired here.

## R7. Refusals before a key is read

Read for every command: where is a key read? `credentialStore()` and the key file are reached from `ChainBuilder::init`, from the key check (`cmdPreflightProbe`) and from `connect`. Each comes after `authorizationGate`. That check lets these through without a record: a dry run, `--variant offline`, giving up, `--preflight yes`, and practice answers. The first three never build a connection.
`--preflight yes` goes straight to the key check, and because it is looked at before the command, it wins over a dry run, `--claude no`, a local provider and giving up. **Decision**: `authorizationGate` treats it as a run of its own that always needs a Claude record.

The tests' safety stop (`setRealRunBarrier`) ends a real run after the record check with exit 99 and counts it. The new test therefore asks for "not 99" and "not counted": a run that only the safety stop ended is a hole. On today's code this turns red for `--preflight yes --share research` on every command.

The CLI backend has no key ring share; its key check ends as a wrong command line today and stays so.

## R9. Ruling 469: where a run stops and what it leaves behind

**After another model's answer.** The guard around the connection is the only place that sees every answer with its full price table. It already has a way to stop its own chain (`halted`) and a mark for the whole program (a record that couldn't be written). **Decision**: a second mark for the whole program, set at the booking, asked before every request, reset at the start of a command. One mark, because a
command can build more than one chain. The command ends with exit 3, as after a record that couldn't be written.

**A missing amount.** The reservation is in the key ring file before the request leaves; only the part above it can go missing. It could go missing in three ways: the file is busy, its lock can't be made, or the program ends while it waits. **Decision (changed by ruling 477)**: the missing part stands in the result line itself, and a second line after the file is written says that it is booked. The first version had a line of its own for the missing part, written a moment after the result line; a program that ended between the two lines left nothing to find, and nobody noticed when that line was damaged.
**Both forms side by side (ruling 477, second part).** The line of its own stays, behind the result line and with the request's id, only so that the first version still finds the amount. The result line decides. If the program ends while it writes the second line, the damaged line stands right behind a result line that holds the amount, and nothing is lost. Old files have the amount in the line of its own only; there a damaged line can't be recovered by the program, so it stops.
In one line, both can't happen: a damaged or missing result line makes the spend file differ from the journal, and the next start stops there. The person's correction writes a result line without the missing part. That is why the request line names the key and its reservation: the next start works out the rest.
The guard knows the missing part before the key ring books it, because it asks the key ring: the reservation of the request that this thread has under way, and the same rule for the answer. So both amounts come from one place. The second line is written outside the session's own lock, because the guard takes the money lock first and the session second.

**At the next start.** Every spend file beside the key ring file is read, because the key is shared by all shares. The place is after the lock for one key ring run: then no other paid run can be between its lines. The amount is added to what the key has spent; the reservation of the lost step stays, as today.

**Not chosen**: a new field in the key ring file (an older program would refuse the file); trying again at the end of the same run (the other program may hold the file just as long; and the next start is needed anyway for a program that ended).

**Another share's spend file.** The reader of the sums gives 0 for a file that can't be opened and passes over a line that it can't read. **Decision**: it says so, and the three places that read other shares refuse. For the run's own share nothing changes: there a cut-off line can be left by a crash, the next line starts on a new line, and the comparison with the journal finds what is missing.
`spend-total` shows the fault beside the sum.

## R10. An answer that can't be used keeps its model's name (ruling 477)

Three readers of answers drop the name when they refuse: `parseMessagesResponse` (src/qt/claude.cpp) reads it after its checks, `MessageStreamAccumulator::result` (src/ai/provider/stream.cpp) sets it only for a good answer, and `OpenAiCompatibleProvider::sendOnce` (src/qt/llm.cpp) reads it and builds the refusal without it. A stream that ends by a time limit or a cancel doesn't reach `result()` at all.

**Decision**: the name is set where the counts are read. For a stream it is known from its first event, so every end after that event keeps it. The counts of a refused answer stay "not given", as MG-5240 decided.

**Who looks at the name of a failed answer.** `bookAnswer` (the key ring and the paid client) takes the higher price of two models; that is right. The session limit (`BudgetedProvider::recordResult`) takes the price of the model that answered, whether it is higher or lower. Today it hardly ever sees a name on a failed answer. With the name kept, an answer of a cheaper model that can't be used would count less than was reserved for it.
**Decision**: it takes the higher of the two. The audit list and the batch list of songs show the name of the model that answered; that is right for them. The song project, the single AI action and the batch don't look at the name; they stay as they are until MG-5268.

**Not chosen**: a name in the failure instead of the answer (every reader would have to look in two places).

## R8. A lock that can't be made (ruling 466)

`SpendLock` ignores the result of its lock. It is used in three places: before each request (limit check and the line about it), when the spend file and the journal are compared at the start, and when a difference is corrected. The comparison only runs when a journal exists and not for `connect`, so it can't be the check of FR-021. **Decision**: a step of its own, right after `authorizationGate`,
which is the first place that knows whether the command line may use Claude. It takes the lock, lets it go, and nothing before it opens the key ring file, a key file or the key store. It stands before the tests' safety stop, so the tests can show it with a run that isn't a practice run.

The other locks on the way to a request already refuse without a lock: `RingRunLock` (with an untrue sentence, FR-023), the spend journal (its text: see Assumptions in spec.md) and the new lock of the key ring file.

**How the tests get such a lock**: a test switch gives the money lock or the run lock a name that no system can make (a folder that doesn't exist is part of it). So the real path of the platform fails, not a pretended result. For the key ring file, whose lock name follows from the path, the test takes the name with a thing of another kind.

**Not chosen**: holding the money lock for the whole run (two runs with separate shares couldn't go side by side); a time limit for waiting (today it waits as long as the other run needs for its check, which is milliseconds).
