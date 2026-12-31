# Feature Specification: The paid test client books what the answering model costs

**Feature Branch**: `feat/mg-5239-paid-client` (id MG-5239, spec folder `specs/5239-mg-5239-paid-client-books-asked-price`), built on MG-5240 (5ecd1ebe8f)

**Created**: 2026-12-27

**Status**: Draft

**Input**: MG-5239: "The paid client books the price of the model that answered, under a key ring lock." Source: `C:/GIT/MidiGenesis-tmp/closeout/cost-places.md`,
points b, O1, O6 and O7; ruling 466 (`judge-5233.md` there, point 1): no lock means no; ruling 469 on the outside reading of this folder (`judge-5239-spec.md` there, its points O1 to O5), and ruling 477 on the outside comparison with the code (`converge-5239.md` there, its points F1 and F2). The rule of rulings 452, 454, 455 and 457 holds here too: what isn't known is booked at the highest it could have cost, never lower.

## Background (facts at 5ecd1ebe8f)

Words used below:

- **Paid client**: the test program `real_validation` and its second name `mg_real_run`. It is the program that makes paid test runs.
- **Worst case**: the highest estimate of a request before it is sent, at the price of the model asked for. It is reserved first.
- **Spend file**: the paid client's own list of what each request cost, one file per share. **Spend journal**: the second record beside it.
- **Key ring file**: the list of the person's API keys (names, limits and what each has spent, never a key itself). The studio's Keys panel, the commands
  `studio keys ...` and the paid client all change it.
- **Closed list**: the errors that surely cost nothing, from MG-5240 (FR-002 there).
- **Record**: the owner's approval file for one paid run.
- **Safe-looking option**: an option that a person would take for "this sends nothing" or "this costs nothing". These fifteen, and no others:
  `--dry-run yes`, `--preflight yes` (the key check), `--consent denied`, `--variant offline`, `--provider local`, `--claude no --local no`, `--choice abandon`, `--resolve ID --choice abandon`,
  `--finish-offline yes`, `--require-authorization no`, `--billable no`, `--acknowledge-duplicate-charge no`, `--cap 0`, `--allowance-usd 0`, `--budget 0`.
  The test holds the same list. Practice answers (`--mock yes`) aren't one of them: such a run never uses a real key. `--help` has its own row in the contract.
- **Dearer model**: a model of which at least one price (input, output, stored input written or read) is higher than that of the model asked for.

What is wrong today:

- **O1**: the paid client books an answer at the price of the model it asked for. When a dearer model answers, the spend file, the journal and the run's total are
  too low, and with them every limit read from them: the share, the song, the run and the profile.
- **b**: the key's own limit had the same fault. MG-4969 and MG-5240 repaired it. This feature only keeps it so, by a test.
- **O6**: the key ring file is read, changed and written back as a whole, without a lock. A paid run reads it once at its start. A key that the person adds during the
  run is lost at the run's next write, and an amount that the run booked is lost when the person saves an older copy. The limit then counts too little.
- **O7**: after "wait and try again" the new reservation takes the amount of the old one. When the price has gone up since, too little is reserved.
- **Refusals**: MG-4538 made every command ask for a record. One way still reads a key without a record: `--preflight yes`, the key check. It also does so beside a dry run,
  and beside giving up a held request. The tests don't show it, because their safety stop ends such a run first.
- **No lock**: before each paid request the client checks the money limit and writes down what it may cost, under a lock that keeps other paid runs out. If the computer can't make this lock, the client goes on without it. Two runs
  can then both see the same free amount and both send.
- **After another model's answer**: the run goes on. Each next request is again reserved at the price of the model asked for and can cost many times that. When the price of the answering model isn't known, nobody can say what the answer cost.
- **The key list is busy when a dear answer is booked**: the key keeps the reserved amount. What the answer cost above it is never booked on the key.
- **F1, an answer that can't be used loses its model's name**: a dearer model answers, but a part of its answer is damaged, or the answer breaks off after it named its model. The program drops the name together with the answer and books the price of the model asked for.
  This happens on every connection: Claude with the whole answer at once, Claude word by word, and servers in the OpenAI style. The studio's keys book by the same rule, so they have the same fault.
- **Another share's spend file that can't be read counts as 0**, and a damaged line in it is passed over. The limit over all shares of a budget profile then has too much room.

## Clarifications

### Session 2026-12-27 (documented decisions; reversible)

- Q: May a run keep the lock while its request is under way? → A: No. The lock is held only while the file is read, changed and written, once before the request (reservation) and once after it (booking). In between the person can change the key ring.
- Q: The person removes the key that the run is using. What happens? → A: The request that is under way is still booked on that key, because it was sent with it. The next request takes the next usable key, with the notice that the run gives today for a change of key. Without another key nothing is sent.
- Q: How does a run notice an older copy of the file? → A: In the key ring nothing ever gets less: a key stays in the list also when it is removed, a removed key stays removed, and the amounts spent only grow. Only the run itself lowers what is reserved. So a missing key, a removed key that is back, or a lower amount shows an older copy. The run then stops and leaves the file for the person to look at.
- Q: Why does the key check `--preflight yes` need a record now, although ruling 372 counted it among the free runs? → A: It sends nothing, but it reads the real key, and the lead's order for this feature is that every safe-looking option is refused before a key is read. Dry runs and practice answers stay free: they read no real key. A key check with practice answers stays free too: it only looks at an invented place in the key store.
- Q: The price went down before "wait and try again". Why keep the old amount? → A: Too much is allowed, too little isn't. The amount is only reserved; the booking after the answer uses the real price.

- Q: The lock can't be made. Why does the run stop before it reads a key, and not only before it sends? → A: Ruling 466. A run that can't send safely has no use for the key, and the person learns it at once instead of in the middle of a run.
- Q: Another model answered. Why does the run stop, instead of reserving at the higher price from then on? → A: Ruling 469. The owner approved a run with one model. Nobody can reserve rightly for a model whose price isn't known, and the person should see at once that another model answers.
- Q: And a cheaper model? → A: The run goes on. Each next request is reserved at the higher price that was asked for, so no limit counts too little.
- Q: An amount couldn't be booked on the key. Who brings it in later? → A: The next paid run, before it reads a key. The amount stands in the spend file of the run that couldn't book it, whichever share that was. If the next run can't book it either, it doesn't start.
- Q: What if the program ends between booking the amount on the key and noting that it is booked? → A: The next run books it once more. Too much is allowed, too little isn't.
- Q: What if the program ends earlier, right after an answer? → A: The line about the answer itself says how much is missing on which key, so there is no moment in which the answer is noted and the missing amount isn't (converge F2, ruling 477).
- Q: What about spend files that the first version of this feature wrote (dcd82139a6), with a `key_missing` line of its own for each missing amount? → A: They are read as before. Such an amount is found nowhere else, so a damaged line in the run's own file that can have been one stops the start until a person has repaired it.
- Q: And when that first version reads a file of today's? → A: It would pass over the new field in the line about the answer. So the old line is written as well, right behind it, with the id of the request, and it finds the amount there. Two things stay open: a program that ends between the two lines leaves only the new field, and versions before this feature know neither form. They take it for "nothing missing". Nothing in the file can stop them; they were never told to look.
- Q: And before that line, or when that line is damaged? → A: The journal then holds the amount and the spend file doesn't. The comparison at the next start finds that, as today, and nothing starts until the person corrects the records. The line about the request, written before it left, names the key and what was reserved on it. So the next start also finds what the corrected request lacks on its key. If the request had cost its worst case only, this books a little too much, once.
- Q: May a spend file of another share have a line that was cut off when a program or the computer stopped? → A: No. Nobody can say what the line held. The refusal names the file and the line; the person looks at it. The run's own share is compared with its journal, as today, so a cut-off line there is noticed when it matters.
- Q: An answer names its model but can't be used. Does it count like an answer? → A: For the money, yes (ruling 477): it was paid at the price of the model that it names. The books take the higher price, and a dearer model stops the run. The text then says that the answer couldn't be used, and not that it is kept.
- Q: And an answer that never arrives, or that is cut off before it can be read? → A: It can't name its model. It is booked at the worst case of the model asked for. Nobody can know more.
- Q: Does keeping the name change the studio's other limits? → A: It must not lower any of them. The studio's limit for one session looks at the name already, so it now takes the higher of the two prices. The song project, the single AI action and the batch keep the asked price here; MG-5268 repairs them.
- Q: Does a practice run need the lock too? → A: Yes, when it books as a paid run does: it goes the same way, so the tests show the real way. Dry runs, offline runs, the local model and giving up don't need it.
- Q: What has to be done before this feature goes into the gate? → A: Ruling 474, word for word: "MG-5239 goes into gate 12; before that: F1, F2, a line that says how to get past a damaged share file, a word when a cheaper model answered, T016's test, plain words for a key without credit; then its words go to the owner (7 of them stand before a send) and its planted faults wait for the owner's yes."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The books show what an answer cost (Priority: P1)

The owner makes a paid test run. The service lets another model answer than the one asked for. The books show the price of the model that answered, and the limits count it.

**Why this priority**: every limit of a paid run rests on these books. Too low means that more money can be spent than was approved.

**Independent Test**: scripted answers, no connection: one from a dearer model, one from a model without a known price, one without a name. Compare the four books.

**Acceptance Scenarios**:

1. **Given** a run that asks for a cheaper model, **When** a dearer model with a known price answers, **Then** the spend file, the journal, the run's total and the key's
   amount all show the usage at the dearer price.
2. **Given** the same run, **When** a model without a known price answers, or a real connection gives no name, **Then** each of the four shows the higher of its own worst case and the usage at the highest known price.
3. **Given** an answer with only one usable count, **When** that count is above its part of the worst case, **Then** each of the four shows its worst case with that part replaced by the count, at the higher price of the two models.
4. **Given** a refusal, **When** it isn't on the closed list, **Then** none of the four shows 0.
5. **Given** a cheaper model with a known price answers, **When** the answer is booked, **Then** the books show the cheaper price: it is what was really paid. The run goes on.
6. **Given** a run with more requests to come, **When** a dearer model answers, or one without a known price, or a real connection gives no name, **Then** the answer is kept and booked, no further request is sent, the run ends with exit 3, and the person reads which model was asked for, which one answered and the amount booked. Without a known price the text says "cost unknown".

---

### User Story 2 - Two programs change the key ring and nothing is lost (Priority: P1)

A paid run is going on. Meanwhile the person adds a key, raises a limit or removes a key in the studio. Both changes are in the file afterwards.

**Why this priority**: a lost amount makes a limit too high, and a lost key or a removed key that comes back is a surprise about money.

**Independent Test**: two writers on one invented key ring file, taking turns and at the same time. Count what is in the file at the end.

**Acceptance Scenarios**:

1. **Given** a run that has read the file, **When** the person adds a key and the run then books an answer, **Then** the file holds the new key and the booked amount.
2. **Given** the Keys panel is open, **When** a run books an answer and the person then changes a limit, **Then** the file holds the booked amount and the new limit.
3. **Given** the person removes a key during the run, **When** the run sends its next request, **Then** that key isn't used, and it stays removed in the file.
4. **Given** the person lowers a limit during the run, **When** the run's next request would go over it, **Then** it isn't sent on that key.
5. **Given** another program holds the file, **When** a person's change waits longer than 5 seconds, **Then** nothing is changed and the person is told why.
6. **Given** the file was damaged, removed or put back to an older copy during a run, **When** the run wants to book or reserve, **Then** it stops before the next request and doesn't write over the file.
7. **Given** an answer that cost more than was reserved for it, **When** the file is held by another program or its lock can't be made at that moment, **Then** the answer is kept, the part above the reservation stands in the run's own spend file, the run stops, and the person reads the name of the key and the amount that is missing on it.
8. **Given** such a missing amount, **When** the next paid run starts, of any share, **Then** it books the amount on that key first. If it can't, it ends with exit 3 before it reads a key, and names the key and the amount again.
9. **Given** a budget profile and a spend file of another share that can't be read or holds a damaged line, **When** a paid run starts or wants to send, **Then** nothing is sent, and the person reads the name of the file.

---

### User Story 3 - No option of the paid client reaches a key without a record (Priority: P1)

Someone types a command of the paid client with an option that sounds harmless, and has no record. The program stops before it looks for a key.

**Why this priority**: the program is banned until this is shown. It has sent a paid request before when a harmless-looking option was used.

**Independent Test**: every command with every safe-looking option, without practice answers, with a pretend key store that counts and a local server that counts.

**Acceptance Scenarios**:

1. **Given** no record, **When** any command runs with any safe-looking option or with none, **Then** no key is read, no key file is opened, nobody connects to the server, and the run
   either stops with a refusal or is one of the runs that need no key at all (dry run, offline variant, giving up).
2. **Given** no record, **When** `--preflight yes` is given, alone or beside another safe-looking option, **Then** the program answers that a record is missing, and reads no key.
3. **Given** a new command or a new switch is added later, **When** the tests run, **Then** they fail until it is part of this check.
4. **Given** the same check with a planted key read, **When** it runs, **Then** it fails: the counter works.

---

### User Story 4 - "Wait and try again" reserves today's price (Priority: P2)

A request was paused because of a limit of the service. The person chooses "wait and try again" later, when the price has gone up.

**Why this priority**: the amount is small and no screen of the studio offers this choice yet. The rule must hold before one does.

**Independent Test**: pause a request, raise the price, choose "wait and try again", read the new reservation.

**Acceptance Scenarios**:

1. **Given** a paused request, **When** the price has gone up, **Then** the new reservation is the old token estimate at the new price.
2. **Given** a paused request, **When** the price has gone down, **Then** the new reservation keeps the higher old amount.
3. **Given** a paused request, **When** the model has no known price any more, **Then** nothing is reserved, the choice is refused with its reason, and the pause stays open.
4. **Given** the new reservation goes over the limit, **When** the person chooses "wait and try again", **Then** it is refused and the pause stays open, as today.

---

### User Story 5 - Without the money lock nothing is sent (Priority: P1)

The computer can't make the lock that keeps two paid runs apart. The owner starts a paid run. It stops at once, says why, and hasn't touched a key.

**Why this priority**: without the lock two runs can spend the same free amount. The ban on the paid client can't be lifted while this is possible.

**Independent Test**: give the client a lock that can't be made, start each kind of paid command, count keys read and requests; then let the lock fail in the middle of a run.

**Acceptance Scenarios**:

1. **Given** a lock that can't be made and a fitting record, **When** any command starts that may use Claude, the key check included, **Then** it ends with exit 3 and the sentence of the contract, and no key, key file or key ring file was opened.
2. **Given** the same, **When** a dry run, an offline run, a run with the local model or giving up starts, **Then** it goes on as before.
3. **Given** a run that has sent one request, **When** the lock can't be made for the next one, **Then** that request isn't sent, nothing is reserved or booked for it, the run sends nothing more and ends with exit 3.
4. **Given** a lock that can't be made, **When** the person corrects a difference between spend file and journal, **Then** both files stay as they are, with exit 3 and the reason.

### Edge Cases

- The answering model has a known price only for short prompts and this prompt is longer: its price counts as unknown.
- The answering model's name is the asked name with a date behind it: it is the asked model.
- The local model answers: it costs 0 and books 0, as today.
- A practice run gives no name: the asked price counts, as today.
- Two programs start at the same moment and the key ring file doesn't exist yet: both changes are in it afterwards.
- A program ends in the middle of a change: the file is the old or the new one, never a half one, and the next program isn't blocked.
- An older version of the program writes the file without the lock: the check of User Story 2, scenario 6, still finds an amount that went down or a key that vanished.
- The same key ring file reached by two spellings of its path is one file.
- A dry run beside `--preflight yes`: the key check counts, so a record is needed.
- Another run holds the money lock: the client waits for it, as today. Only a lock that can't be made is a refusal.
- Two requests of one run are under way when another model answers one of them: the other one is still booked when its answer comes; no new one is sent.
- The last answer of a run comes from a dearer model: the results are kept, and the run still ends with exit 3 and the text.
- The key with a missing amount was removed in the meantime: the amount is booked on it, because a removed key keeps its amounts. If the key isn't in the list at all, the run doesn't start.
- The program ends after the answer is in the journal and before it is in the spend file, or that line is cut off: the next start stops, because both files differ. It is the same for a run of another share with the same key list. After the correction the run after it books the missing part on the key.
- A correction without a request's name can't name a key: nothing is booked on a key for it, and the text of the correction shows the amount.
- The answer cost no more than was reserved, and the key list is busy: the key keeps the reserved amount, which is enough. Nothing is missing; the run stops.
- An answer from a dearer model has a damaged part: the program can't use it. It is booked at the dearer price, the run stops, and the person reads both names.
- An answer comes word by word from a dearer model and breaks off, or the person cancels it: the name came first, so the worst case counts at the dearer price.
- An answer never arrives: it names no model, so the worst case of the model asked for is booked.
- An error of the service names no model: it isn't an answer. It is booked by the row for errors and stops the run as today.

## Requirements *(mandatory)*

### Functional Requirements

Booking (O1, b)

- **FR-001**: The paid client MUST book an answer in the spend file, the spend journal, the run's total and the key's amount by one rule. It is the one that MG-4969 and MG-5240 set for the studio, with the highest known price for a price that isn't known (ruling 469):

  | What came back | Booked |
  |---|---|
  | both counts usable, the answering model has a known price | the usage at that price |
  | both counts usable, but no known price, or a real connection gave no name | the higher of the worst case and the usage at the highest known price |
  | one count usable | the worst case; the usable count replaces its part when it is higher. Both parts at the higher price of the asked and the answering model, or at the highest known price when the answering model has none |
  | a whole answer that the program can't use, or one that broke off after it named its model | as in the row above, for every usable count that was read; also when both counts are usable, because such an answer isn't trusted to be complete |
  | no usable count, or an error that isn't on the closed list | the worst case, at the same price as in the rows above when the answer names a model |
  | an error on the closed list | the key's amount: 0. The journal: 0 for a rate or spend refusal, and the worst case for the others. The spend file and the run's total keep the worst case. All as today (FR-003) |

- **FR-002**: With both counts usable and a known price, the four amounts of one answer MUST be equal, apart from rounding by one millionth of a dollar. In the other rows each book uses the worst case that it reserved itself: the paid client reserves a little more than the key ring does, so the amounts differ by that margin and none is below its own worst case.
- **FR-003**: The journal MUST book 0 only for an error on the closed list. The spend file keeps such a refusal at the worst case until the owner's reconciliation, as today, and the existing
  comparison of both files MUST still accept this difference and no other.
- **FR-030**: Every connection MUST keep the name of the model that an answer gives, also when the answer can't be used or breaks off after it: Claude with the whole answer at once, Claude word by word (also when the time runs out or the person cancels), and servers in the OpenAI style. No limit of the studio may count less because of that name. The line to MG-5268 runs here: the session limit looked at the name already, so it takes the higher of the two prices from this feature on. The song project, the single AI action and the batch don't look at the name of such an answer; they keep the price of the model asked for until MG-5268, which also gives all four one shared rule.
- **FR-004**: The result line of an answer whose price is unknown MUST say so, with the name that the answer gave (or that it gave none).
- **FR-005**: What the paid client reserves before a request doesn't change. FR-024 keeps that safe: after an answer that costs more than the asked model, no further request is reserved.
- **FR-031**: When a cheaper model with a known price answers, the run goes on, and the person MUST read once in that run which model was asked for and which one answered.
- **FR-024**: After an answer from a dearer model, from one without a known price, or without a name from a real connection, a run MUST NOT send another request with any of its parts. The answer is booked, and kept and used like any other if it can be used. The run ends with exit 3, also when no request was left. An answer that names a dearer model and can't be used counts here too.
- **FR-025**: The text of FR-024 MUST name the model asked for, the model that answered (or that it gave no name) and the amount booked. Without a known price it MUST say "cost unknown" beside the amount. It MUST say whether the answer is kept or couldn't be used.

Key ring (O6)

- **FR-006**: Every change of the key ring file MUST be made in one step that no other program of this version can interrupt: take the lock, read the file, change it, write it, release the lock. This
  holds for the paid client, the Keys panel and every `studio keys` command that changes the file.
- **FR-007**: A paid run MUST decide on the file as it is at that moment: which key is active, its limit, whether it is removed, and all limits taken together. A change by the person counts from the run's next request.
- **FR-008**: A change MUST wait at most 5 seconds for the lock; the window waits at most 2 seconds, as for its other records. Then nothing is changed and the person sees that another program is using the key list and that they can try again (or, if the lock can't be made at all, that: FR-023). A paid run treats this like a file that can't be
  written: it sends nothing more, and its text says that the run was stopped.
- **FR-026**: When an answer cost more than was reserved for it, the part above the reservation MUST be in the run's own spend file, with the name of the key, before the key ring file is asked for, and in the same line that notes the answer. The line about the request, written before it is sent, MUST name the key and the amount reserved on it. The line that the first version of this feature wrote for it (`key_missing`) MUST follow behind it, with the id of the request, so that this version doesn't take the amount for booked. When the part is booked on the key, that MUST be noted there too, with the amount. If it can't be booked, the run stops, and its text names the key and the missing amount, never the key itself.
- **FR-027**: A paid run MUST look for such missing amounts in the spend files of all shares beside its key ring file, and book them on their keys, before it opens a key file or the key store. An amount that stands in both forms counts once. Amounts that stand only in the old form count too. A damaged line in the run's own spend file that can have held such an amount MUST stop the start with exit 3 and name the file and the line, unless the line about the answer right before it holds the amount. An answer that a person's correction of the records added counts with what it cost above the reservation on its key. Such a correction MUST add the line about the answer when the request has none, also when the spend file already counts enough: without it nothing says what the key lacks. A run MUST also compare the spend file of every other share with its journal, as it does with its own, because the line about an answer can be missing there without a trace. If one can't be booked, the run ends with exit 3 and names the key and the amount. This also holds for a practice run with a share, and not for a dry run or the key check, which send nothing.
  Too much is allowed on a key, too little isn't. In three orders an amount counts too high: the program ends after the key list is written and before `key_booked` is noted (twice); the line about the answer can't be written but the key list can (twice, after the person's correction; the run says that the record failed and stops); and a corrected request whose answer line was lost counts with the client's own worst case, which is a little above the reservation on the key.
- **FR-028**: A spend file of another share beside the key ring file that exists and can't be read, or that holds a damaged or cut-off line, MUST NOT count as 0. A paid run ends with exit 3 before it reads a key, a run that meets it later sends nothing more, and a practice dry run says that a real run would be refused. The text names the file, and the line if there is one, and where it stands how to repair it.
- **FR-029**: From the moment that a run has sent a request, no text of it may say that nothing was changed.
- **FR-009**: Before it writes, a paid run MUST check that the file still holds every key that it last saw, that no removed key is back, and that no amount spent or reserved is lower than it last saw. If one of these fails, or the file is gone or can't be read, the run MUST leave the file as it is, say so, and send nothing more.
- **FR-010**: When a key is added or removed, the key's secret and the file MUST not come apart: a failed file change leaves no new secret behind, and removing keeps today's order.
- **FR-011**: Commands and panels that only show the key ring MUST work without waiting for the lock.

Pause (O7)

- **FR-012**: "Wait and try again" MUST reserve the higher of the old amount and the old token estimate at the current price; where a token can be billed as ordinary or as stored input, the dearer price counts.
- **FR-013**: Without a known price for a request that had one, or without current prices, "wait and try again" MUST be refused with the reason; the pause stays open and nothing is reserved. The other choices need no price.

Refusals before a key is read

- **FR-014**: `--preflight yes` without practice answers MUST need a record like a paid run of that command, on every command, also beside a dry run, an offline variant, `--claude no`, a local provider or giving up a held request. Without a fitting record it ends with exit 3 before the
  key ring file, a key file or the key store is opened.
- **FR-015**: The tests MUST run every command of the program with every safe-looking option that it takes, alone and in pairs, without a record and without practice answers, and MUST show for each: 0 reads of the pretend key store, 0 key files opened, 0 connections at the counting server, 0 requests built, and that
  the tests' own safety stop wasn't what ended the run.
- **FR-016**: The list of commands and switches in that test MUST be compared with the program, so that a new one makes the test fail.
- **FR-017**: The test MUST include a control that shows that both counters count.

No lock (ruling 466)

- **FR-021**: A command that may use Claude MUST take the money lock once and let it go again before it opens the key ring file, a key file or the key store. If the lock can't be made, it ends with exit 3 and says so. This holds for the key check and
  for a practice run that books like a paid one, and not for a dry run, an offline run, the local model, the CLI backend or giving up.
  `resolve` needs the lock too, unless it gives up the request, although it can't send: it decides about a request that may have cost money.
- **FR-022**: If the lock can't be made for a later request, that request MUST NOT be sent, reserved or booked, the run sends nothing more and ends with exit 3. If it can't be made for comparing or correcting the spend records, nothing is changed and the command ends with exit 3.
- **FR-023**: Where a lock can't be made, the text MUST say that, and not that another program or run is busy. This holds for the money lock, the key ring file and the lock that lets only one key ring run go at a time.

Limits

- **FR-018**: No confirmation text changes, except a number in it that is wrong. Every new or changed text is listed in the plan for the owner.
- **FR-019**: Nobody runs the paid client outside its automatic tests, with any option, until this feature has passed and the engineering lead lifts the ban (rulings 456 and before). Passing the tests doesn't lift it by itself.
- **FR-020**: For each of FR-001, FR-006, FR-009, FR-012, FR-014, FR-021, FR-022, FR-024, FR-026, FR-027, FR-028 and FR-030 a planted fault MUST be prepared that turns that rule's test red. They are run only after the owner has agreed.

### Key Entities

- **Booked amount**: what one request adds to a book; has the request, the amount, and whether the price was known.
- **Key ring file**: keys by name with limit, amount spent, amount reserved, removed or not; changed only under the lock.
- **Missing amount**: the part of an answer's cost above its reservation that isn't on the key yet; has the key's name, the amount, and whether it has been booked since. It stands in the spend file of the run.
- **Pause**: a stopped request with its token estimate and the amount that was reserved for it.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each row of FR-001 the books of a scripted run show the amount worked out by hand, to the millionth of a dollar.
- **SC-002**: Two writers that each make 200 changes to one key ring file at the same time lose none of the 400.
- **SC-003**: No command with a safe-looking option reads a key or connects without a record: 0 of all rows, with every command of the program in the list.
- **SC-004**: After a price rise the reservation of "wait and try again" is never below the old token estimate at the new price.
- **SC-005**: All tests of the paid client, the key ring, the Keys panel and `studio keys` that were green before are green after, apart from those that this spec names as changed.
- **SC-007**: With a money lock that can't be made, 0 keys are read and 0 requests are built in every command line that may use Claude; with a lock that can be made, each of these lines gets past this check.
- **SC-008**: After an answer from a dearer or unknown model, 0 further requests are sent, in a run with several requests to come.
- **SC-009**: With the key list held while a dear answer is booked, the key's amount after the next run's start is the full cost of the answer, to the millionth of a dollar.
- **SC-006**: No test connects to a provider or opens the computer's own key store.

## Assumptions

- MG-5240 (5ecd1ebe8f) is merged first; its closed list and its rule for one usable count are used, not copied.
- The confirmed prices in the paid client stay as they are; this feature adds no price.
- One confirmed price holds only up to 100,000 input tokens, and the paid client refuses a longer request to that model before sending. If the service still reports more, the true price isn't known: the spend file, the journal and the run's total take the row "no known price", the key ring books the usage at the known price. The run stops then (FR-024). If this model answers for another one, the key ring always takes the row "no known price", because it can't see the limit; it then books too much, never too little.
- The highest known price is the highest among the prices that the program knows. A model that is dearer than all of them can still cost more than was booked. That is why the run stops and the text says "cost unknown".
- Windows locks hold for one login session only: a scheduled job and the desktop, or two people logged in at once, each get a lock of their own. The money lock, the lock for one key ring run and the lock of the key list are of this kind. MG-5254 repairs it. Until then paid runs must come from one login session.
- The studio itself doesn't look for missing amounts. For an answer of the paid client, the next paid run books them; until then the studio's own limit for that key has too much room by that amount. For an answer in the studio nothing writes the amount down, so nobody counts it later. Its text therefore says "are not counted on key", without "yet".
- The studio's other limits (session, project) still use the asked price where a price isn't known (MG-5240). Only the key's amount, which both programs share, follows FR-001 here.
- An answer that can't be used and comes from a dearer model still counts at the asked price in three limits of the studio: the song project, the single AI action and the batch. MG-5268 repairs them, on top of this feature.
- Old spend files and journals stay as they are; nothing is booked again.
- Programs built before this feature don't know the lock. They mustn't run beside a new one; FR-009 finds the harm but can't prevent it.
- On Linux and macOS the lock works between programs of one user. The known gap of its folder is MG-5233.
- The order in which removing a key deletes the secret and marks the file is the subject of MG-4683 and isn't changed here.
- The separate program `provider_smoke` isn't part of this feature.
- The spend journal has a lock of its own. It refuses when that lock can't be made, but its text says that the lock "was not free". That text belongs to the studio's money code and isn't changed here.
