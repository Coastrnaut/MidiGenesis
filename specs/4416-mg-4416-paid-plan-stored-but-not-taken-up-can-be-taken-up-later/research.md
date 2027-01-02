# Research: A paid plan that is stored can be taken up later

Read at 02ccc5a8ff, without a build. Nothing was reproduced.

## R1. When does a plan wait?

The order in song create is: the request is recorded and its ID saved in the flow record (`studio_song.cpp:636-637`), the send, the planner stores the result with the plan (`llm_song_plan.cpp:1072`), the flow
record is saved with `reached` = plan (`:775`). A failure between the last two leaves a stored plan whose ID the flow record knows. So the plan is always found through the record.

A second way: a refused plan that the person repaired in the studio (`repairRefused`) becomes Proposed under the same ID. `--resume` refuses it today as well.

## R2. Can a damaged plan be told from a good one?

Yes. `history()` reads the text and the parts from the store and compares the fingerprint of the parts (`llm_song_plan.cpp:1337-1352`); what can't be read stays empty while the status stays Proposed. A damaged event isn't
listed at all, so the request then has an unknown outcome and is refused as today.

## R3. Why stop at `--abandon-uncertain` and not only say it?

The command isn't a conversation: a sentence printed just before a send can't be answered. The lead's rule asks that the person can take the plan up before a second payment. **Decision**: refuse and name both ways. **Alternatives**: say it and send
(AC-4 read literally; the person can't act on it); take the plan up although another one was asked for (does something else than the person said); ask on the console (scripts would hang).

## R4. Why the ID in the new option?

A plain `--abandon-stored-plan` could stand in a script for good and pay every time. The ID is known only from the refusal or the status. **Alternative**: `--abandon-uncertain` twice; hard to explain.

## R5. What if the new request brings nothing?

Today the abandoned ID is pushed and the record keeps only the new request. Then the first plan could not be found again. **Decision**: `set_aside` in the same write as the new request's ID, removed when a plan is
taken up. No extra write is needed when the request fails, so a failing disk can't lose it.

## R6. Private marks

With `--provider` given, a song with private marks is refused before the flow is read (`:445`), also when nothing would be sent. That stays; without `--provider` the waiting plan is taken up.

## R7. The studio's page

It has one record only, the planner's, so AC-1's case doesn't exist there. But `flowSnapshot` gives the step Review for every Proposed status (`src/composer/ai_song_flow.cpp:119-122`), and the page sets `proposal_` only when the parts were read
(`src/gui/ai_song_flow.cpp:128`), then reads it at `:155` and `:157` without a check. With a damaged plan that is a read of an empty value.

## R8. Exit code and code name

A refusal is 7. `studio.song.uncertain` would be wrong, because the outcome is known. **Decision**: `studio.song.plan_stored`. A damaged plan keeps `studio.song.uncertain`: its way on is `--abandon-uncertain`, as today.
