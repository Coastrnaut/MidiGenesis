# The five dispositions

Read at 7a05ba6ab5. The text under "Ledger note" is for the notes of the passed feature.

## MG-682: comparing two arms, stopping when satisfied

- **Promised**: FR-006, two arm records can be compared; FR-001, an option to stop when the goal is reached.
- **Today**: `compareArms` (src/orchestration/revision_arms.cpp:326) has no caller in the product. The option (`:218`) is never switched on. One arm is run by `studio auto` (src/cli/studio/studio_auto.cpp).
- **For the person**: nothing is lost. Both work offline and cost nothing. Running every round is what a fair comparison needs.
- **Decision**: accepted as it is.
- **Ledger note**: "MG-5232: the comparison of two arm records (FR-006) and stop-on-satisfied (FR-001) exist and are tested, but no product command uses them. Offline, no cost. Accepted as it is; a command for them would be a new id."

## MG-1211: the tool bridge without a journal

- **Promised**: FR-008, "with a journal" the host records each tool call before and after.
- **Today**: the host does so when it is given a journal (tests/tools/cli_bridge/bridge_host.cpp:114-128). The experiment tool gives it none; the reason stands at tests/tools/real_validation.cpp:8387: one Claude Code process for each role can't be continued turn by turn. The product has no
  tool bridge.
- **For the person**: if the experiment tool is stopped in the middle of such a process, the tool calls until then aren't kept, and the role has to be asked again from the start.
- **Decision**: accepted as it is (ruling 504).
- **Condition for lifting the ban on `real_validation`**: a run through Claude Code that stopped in the middle of a role isn't continued by itself. A process that started and brought no saved answer counts as a request that may have gone out, and the program never starts it again by itself. This holds today for runs with a checkpoint: the start is written first, and such a process is refused as `real.uncertain`, "not restarted" (tests/tools/real_validation.cpp, `runCliLoopCell`). Without a checkpoint there is nothing to continue. Asking again is a person's step. If turns are to be continued, the journal needs its own id first.
- **Ledger note**: "MG-5232: FR-008 holds where a journal is given; the experiment tool gives none for Claude Code, because one process can't be continued turn by turn. Accepted (ruling 504). Before real_validation is allowed again: a process that started and brought no saved answer counts as a request that may have gone out, and the
  program never starts it again by itself. This holds today for runs with a checkpoint (`real.uncertain`). Asking again is a person's step."

## MG-3592: stop after a scope leak

A scope leak is an AI answer that changes notes outside the asked place.

- **Promised**: FR-006, "The live protocol MUST stop on scope leak".
- **Today**: such an answer is refused and the song stays as it is. The leak is written beside the call (src/gui/cli_verb_transport.cpp:221) and named in the record afterwards only if the outcomes file is given with `--outcomes` (src/cli/studio/studio_proof_d.cpp:116-119); without it the row says "not_recorded" and no leak is counted. The check before a send (src/ai/cli_send_guard.cpp, `decideSend`)
  doesn't look at it, so the next send of proof D can start. A failed writing of the leak isn't told.
- **For the person**: at most three more sends of the subscription after a leak; no notes are lost.
- **Decision**: own id, MG-5357 (the lead's decision of 2026-12-29).
- **MG-5357**: "Proof D starts no further send after a scope leak".
  - *Scope*: the check before a send of proof D knows whether an earlier answer of proof D leaked, in every song.
  - *AC-1*: after an outcome with a scope leak, the next send of proof D is refused with the reason, and nothing is started. Planted: the check ignores the leak.
  - *AC-2*: a check that is missing, damaged or couldn't be written counts as "not known" and refuses as well, with its own reason. An answer lost in a crash doesn't end proof D for good; the spec of MG-5357 says how.
  - *AC-3*: sends outside proof D are as before.
- **Ledger note**: "MG-5232: FR-006's stop on a scope leak isn't enforced before the next send; the leak is refused and recorded, and is named in the record afterwards only if the outcomes file is given with `--outcomes`. MG-5357 builds it. The weekly stop at 79% in the same sentence is replaced by the owner's
  decisions 338 and 341 (100%)."

## MG-3662: a usage reading every five minutes during a run

- **Promised**: FR-007, a reading at Send when the last is older than 600 seconds, and every five minutes while a run is going.
- **Today**: the first half is used (src/gui/cli_send_preview.cpp:239). The five-minute rule `runReadingDue` (src/ai/cli_usage_reader.cpp:127) has no caller. The factory run reads before every send, and once more after waiting for the lock (src/ai/factory/factory_run.cpp:2251, :2268).
- **For the person**: no send starts on an old figure. Between two sends of a long song the shown figure can be older than five minutes. A reading then couldn't stop anything, because the running song isn't cut off.
- **Decision**: accepted as it is.
- **Ledger note**: "MG-5232: the five-minute reading of FR-007 isn't built in; the factory run reads before every send instead, which is stricter for what may start. During one long song the figure isn't renewed. Accepted as it is."

## MG-4048: the list of places with several paid requests

- **Promised**: FR-007, every such place is listed with file and line and keeps its answers or gets its own id.
- **Today**: the list in its research.md (R5) left two places unchecked and misses some.
- **For the person**: no answer is lost. The full list (research.md R2 of this folder) finds five places, and all keep their answers. The one that R5 marked "needs its own id" is repaired by MG-4103.
- **Decision**: already repaired by another id; the list is completed here.
- **Ledger note**: "MG-5232: the list of FR-007 is completed in specs/5232-mg-5232-mg4666-leftovers/research.md R2. Every place that sends several paid requests for one action keeps its earlier answers; the open one of R5 is repaired by MG-4103. MG-4400 stays open for the display after a failed storing."
