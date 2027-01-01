# Research: MG-4409

All findings are read in the code of 02ccc5a8ff, not reproduced.

## R1 Where the check belongs

- **Decision**: in `runFactory`, twice: beside the safety-stop check (factory_run.cpp:832, before `resolve`, which may start `claude --version`) and after
  `recoverSending` (:871), with the lock held.
- **Rationale**: both programs and the studio come through this function. The first check keeps program starts at 0. The second closes the gap in which another runner dies
  after the first look; `recoverSending` has just marked its send.
- **Alternatives considered**: in `factory_batch_cli.cpp` only (the studio and any later host could forget it; the planted fault of AC-1 names exactly this kind of gap); only after
  the lock (a program start could happen first, and the takeover would already have been written).

## R2 What "uncertain" means

- **Decision**: the state that `cellStates(run, runnerLive)` gives, with `runnerLive` from `runnerAlive`. A send of a live runner is "sending", not uncertain; it goes on to the lock
  and gets `factory.runner_busy` as today.
- **Rationale**: status, studio table and check read the same function, so the person never sees "failed" and is refused as uncertain, or the other way round.
- **Alternatives considered**: a list of codes (timeout, network, offline_stopped, runner_gone); it would miss the next code that is added.

## R3 A song with several tries

- **Decision**: the last try decides.
- **Rationale**: a try that was refused before the send leaves the accepted risk unused. The studio reads the last try too.
- **Alternatives considered**: any uncertain try in the history asks again; the person would then meet the refusal forever, also after a try with a known end.

## R4 Refusal or terminal question

- **Decision**: refusal with an option.
- **Rationale**: the program has no terminal questions today; Music and other scripts would hang. `studio song create` does the same with `--abandon-uncertain`.
- **Alternatives considered**: a yes/no question when the input is a terminal: two behaviours to test and explain.

## R5 Who is affected

- `factory interleave` clears `rerunCell` (factory_interleave.cpp:314) and `factory run` takes only songs without a try (:907-911): both never meet the check.
- Existing tests that rerun an uncertain song without a yes: factory_run_check.cpp:745-750 (attempt 2 of an interrupted send). It needs `acceptUncertain`; it is changed by name, and its other
  claims stay. Reruns at :641, :871, :1017, :1362, :1403, :1444, :1514 and :2119-2139 have to be read one by one when the check is built; one that turns red is either such a song
  (add the acceptance) or a fault of the check.
- `fac::kRestartCostText` (approval text, MG-4397) already says "an uncertain song may already have cost once". It stays word for word.

## R6 The studio's stale table

- **Decision**: `rerunSelected` believes its table for the question, the runner believes the folder. A refusal `factory.rerun_uncertain` makes the page read the folder again.
- **Rationale**: the page's table can be older than the folder when the command line works on the same run.

## R7 What changed on main since (2026-12-31)

- **Decision**: `--pay-again` of MG-1373 gives both yeses on the command line; `RunOptions` keeps two (`payAgain`, `acceptUncertain`).
- **Rationale**: the studio asks two different questions. A yes to "nobody knows how it ended" isn't a yes to "the answer is stored"; so the runner still says when it finds an answer.
- **Alternatives considered**: one yes in `RunOptions`: the studio would then pay for a song whose answer has been found after the question.
- Tests that rerun an uncertain song and now give the yes: factory_run_check (interrupted cell; MG-5006 "ended before the stop"), factory_ended_now_check ("only"),
  factory_reply_recovery_check (changed reply, no receipt), test_factory_held_files (E), test_factory_stop_key (the ended rerun), factory_ask.cmake (song 4). Their other claims stay.
