# Is "needs engineering" still true? Part c (2026-12-23)

Nine items on AI providers, privacy, cost and recovery. All nine still have a gap on main c5a5429958, but parts of seven are
finished. Four items need a new id for one part (five tasks); everything else has an open or reserved id. Seven ids need one more
sentence. I also found four places where engineering ids or tests contradict each other or overlap; these should be settled first.

Everything here is **read**, not run: code and guides of main c5a5429958, the engineering ledger copy of 09:11 EST, the list of
reserved ids (up to MG-4404) and open branches where named. Work files: `C:/GIT/MidiGenesis-tmp/research-r/runs107/`.

## Verdicts

| Item | What the person cannot do or is not told | Verdict | Ids |
|---|---|---|---|
| RP-283 | Some failure paths have no test, and a possibly paid song is sent again from the command line without a question | **new ids** (T1, T2), rest waits | MG-4355, MG-3505, MG-2971, MG-3990 |
| RP-468 | A plan cut at the output limit is lost after one paid request | waits | MG-4325 (reserved), MG-4205 |
| RP-526 | Roles can read the whole song; nothing can be held back in the window | part finished | MG-3993, MG-3992, MG-3991, MG-1227, MG-4036 |
| RP-529 | The cost estimate leaves out the thinking that is sent back; no rates of cut answers | part finished | MG-1374, MG-1375, MG-2648, MG-2649, MG-3515, MG-3516 |
| RP-594 | No saved record of a call in the studio, no time to first word, no tested abilities | waits | MG-3994, MG-3995, MG-4207, MG-2237, MG-1361 |
| RP-596 | What Claude Code's provider keeps; the exact text on every route; song comments go out unmarked | **new id** (T3), rest waits | MG-4001, MG-4323 (reserved), MG-3863, MG-3992 |
| RP-597 | Which requests are really repeated | part finished | MG-3990, MG-4369 (reserved), MG-1627, MG-2449, MG-2450, MG-1307 |
| RP-598 | Finish a stopped song without starting again | **new id** (T4), rest waits | MG-3958, MG-3959, MG-1689 |
| RP-740 | Whether LM Studio opens other tools to its callers; the guide describes a fallback that nobody calls | **new id** (T5), one sentence | MG-3990 |

Count: new id 4, waits 2, part finished 3, finished 0, not worth building 0 as a whole (single parts below).

## Settle these first

1. **A test holds the wrong guide text in place.** `backlog.r8_265.ac02_retry_rules` compares the table in `ai-composer.md` with
   `resilientRetryPolicy()` (`tests/core_standalone/run_trace_check.cpp:275`). No product code calls that function. So the test demands
   "`rate_limited`: repeats", while the shared pipeline and the studio set the repeats to 0 (`src/qt/provider_factory.cpp:282-289`,
   `src/qt/studioprefs.cpp:134`, `src/gui/ai_connection.cpp:302`, `src/gui/provider_studio.cpp:965`). When MG-3990 corrects the table,
   this test turns red. It should read the policy of the shipped routes.
2. **MG-3990 AC-3 names the wrong number.** It compares the guide with "the default of maxRateLimitRetries". That default is 2
   (`include/midigenesis/ai/budget.h:103`); the 0 is set by each route. As written, the test would ask for the false sentence.
3. **MG-3994 and MG-4207 build the same layer and disagree.** The branch `feat/mg-4207-session-audit-stored` already saves a record
   for each call that goes through `applySpendSafety`. MG-3994 AC-4 says: no record possible, no call. The branch keeps the answer,
   tells the person and goes on (`TellingAuditPort`). The project rule says to pause paid work when saving fails, so I propose: keep
   the answer, hold the next send. The branch's guide still says "Every exchange", which is not true for Claude Code and the check in
   the provider window.
4. **MG-3992 and MG-4303 (with MG-4338 to MG-4345) are the same feature**, private tracks; MG-1306 asks for part of it too. The
   spec of MG-4303 does not name either. One should carry the work and the others point to it.

## New tasks

For each I looked at the names of all 199 unmerged branches and found none that fits.

**T1. The untested failure paths get a test (RP-283).**
- Evidence: seven of the 21 weak or untested paths still have neither a test nor an id: the question about a lost answer (PR-03;
  `test_composer_resume_run.cpp:220` asserts that there is none), closing and killing the studio during a batch (FA-03, FA-04;
  `setCloseAsk` is used by no test), Ctrl+C and a killed campaign (CL-11, CL-12), a tool server that ends with unsaved candidates
  (TS-06), and a song that is open elsewhere (TS-08). An eighth, the cancel notice to a tool server (TS-01), is marked open in
  the table since 22 December, but the guide says nothing.
- Change: one test for each path, and one sentence in the guide for CL-11 and TS-01. Behaviour changes only where a test shows a fault.
- Test: Cancel and Abandon send nothing, Retry sends once; after "No" the batch goes on, after "Yes" no new song starts; after a kill
  the cell is uncertain and nothing is sent; a resumed campaign does not repeat the finished job.
- Planted fault: Retry sends twice. The rows of `failure-paths.tsv` are added, so that a missing test is seen.
- Priority: medium. Some may pass today.

**T2. The command line asks before it sends an uncertain song again (RP-283, FA-09).**
- Evidence: the studio asks since MG-3914. `factory rerun --cell N` starts at once (`src/cli/factory_batch_cli.cpp:501`), although the guide
  promises a confirmation (`docs/guides/troubleshooting.md:53`). MG-4397 changes only the approval text.
- Change: for an uncertain cell the command refuses, says that the song may already have been paid for, and names the option that
  accepts this. Held, failed and refused cells stay as they are.
- Test: stand-in program, uncertain cell: without the option 0 sends and a named code; with it exactly 1.
- Planted fault: the check left out of `midigenesis_ws factory`, present only in `midigenesis factory`.
- Priority: medium (cost). It changes a command that Music uses; tell Music first.

**T3. AI verbs tell the model that song text is not an instruction (RP-596).**
- Evidence: track names are cleaned (MG-3551), and roles get a chart without comments (`src/orchestration/song_tools.cpp:833`). The AI
  verbs send the chart text as it is, with every comment (`src/ai/verbs.cpp:617`), and with no standing text
  (`src/ai/api_verb_route.cpp:46`). No sentence says that the song is data. A chart from someone else can hold "ignore the request" in a
  comment. The harm is limited: an answer changes nothing until the person applies it. But it is paid for, and Ask can answer falsely.
- Change: one sentence in the request says so, and **Ask** and **Section edit** leave comments out. **Global change** returns the whole
  chart, so there the comments stay and only the sentence is added.
- Test: a chart with a marked comment: the mark is in no Ask or Section edit request, on either connection; the sentence is in all
  three; the song and its comments are unchanged after Apply.
- Planted fault: the comment left in on one connection.
- Priority: low to medium. After MG-4314 and MG-4323, which change the same text.

**T4. Make only the missing parts of a stopped song (RP-598).** Proposed as row D in `lost-tasks-1223.md`; still without an id.
- Evidence: after `--time-limit` the command keeps the parts and prints "remaining parts" (`src/cli_ws/ws_cli.cpp:2168-2177`). Nothing reads
  that list. The program works stage by stage (`tests/core_standalone/time_stop_check.cpp:50`), so after a stop **parts** are missing,
  not whole sections. The text of the item ("resumes at section 3") does not fit this.
- Change: a command takes the stopped draft and its list and makes only these parts.
- Test: stop after any part, continue: the list is empty, and every kept part has the same hash. A draft that was changed in between is refused.
- Planted fault: one kept part made again.
- Priority: low, unless songs are often stopped by the limit.

**T5. LM Studio's tool-server settings shown as on, off or unknown (RP-740).** Row F in `lost-tasks-1223.md`; still without an id.
- Evidence: the program reads one setting, the prompt log (`src/ai/provider/local_server_log.cpp:29`). The guide says that the others are
  unknown (`docs/guides/privacy-security.md:535-537`), so the person is not misled.
- Change and test: as in row F; three sample files give on, off and unknown. Planted fault: a missing setting shown as off.
- Priority: low. The names of the settings must first be read from a real file, which only the owner has.

## Sentences for ids that are already open

| Id | Gap in its text | Sentence to add, with planted fault |
|---|---|---|
| MG-3990 | Leaves out three promises: a local model that answers for a failed one (`ai-composer.md:942-945`; `sendWithLocalFallback` has no caller), renewing a used-up budget (`:176`; `renewSession` has no caller) and the overview on reopening (the studio shows only a count, `src/gui/session_controls_bar.cpp:196`). The docs commit e98d2f80de, not yet on main, keeps all three | The guide names no choice that no window or command offers [planted: one of the three sentences restored] |
| MG-4325 | Its one line does not speak of cost, words or the second route (**Generate > Compose**, `src/ai/ai.cpp:315`) | The worst cost of both requests is reserved first, and the message says "continuing once"; the same holds for **Generate > Compose**, or the text says that it stops there [planted: a second send without a reservation; the present text "The plan was not valid", `src/gui/ai_song_flow.cpp:224`] |
| MG-1374 | Compares estimates for long tool lists and Unicode, not for thinking. `src/ai/keys/budget.cpp:79-91` leaves out the blocks that `src/qt/claude.cpp:81-88` sends back | A turn with 40 kB of kept thinking raises the estimate, and text is not counted twice [planted: today's code] |
| MG-2648 AC-1 | Does not ask that a route uses the check; `precheckPlan` has no caller (`src/ai/keys/budget.cpp:376`) | A run of several calls is checked as a whole before its first send [planted: no caller] |
| MG-1227 | Its criteria pass without a window: the choice exists only in a `studio` command that cannot send to a provider | The person can choose it in the window, and a real role request obeys it [planted: the choice stored, the request unchanged] |
| MG-4355 | Speaks of the second recovery file only. A file without one readable record is passed over in silence (`src/gui/document.cpp:582`) | Such a file is named and kept [planted: silence] |
| MG-2537 | Warns about exports only. "Transcripts are off: nothing is written" and the delete question do not say that the provider or LM Studio keeps its own copy (`src/gui/provider_studio.cpp:765`, `src/gui/transcript_controls.cpp:121`) | Both texts say so [planted: the sentence missing in one] |

A wish, not a gap: MG-1689 could also state how soon the first note sounds while a song is being made (RP-598). MG-2237 AC-3 speaks of a
repeat "with a key", like MG-1364 AC-1, which the lead already wants to amend (note at MG-4369). Both should be amended together.

## Evidence per item

**RP-283.** The map of 22 December had 21 weak or untested paths. Now: four fixed (ST-08 and ST-12 by MG-3913, FA-01 and FA-02 by
MG-3914, both passed); one needs nothing, because the guide states the limit (ST-06); three wait for ids (ST-10 MG-4355, ST-23 MG-3505,
ST-26 MG-2971); ST-09 needs the sentence above; PR-05, PR-06 and PR-07 are promises without a control; nine are in T1 and T2. The
sentence that **No** discards the recovery file is wrong on main (`docs/guides/professional.md:195`); the docs commit e98d2f80de, not yet on main, no longer has it.
New windows for the three promises are not worth building now: correct the text.

**RP-468.** `setContinuation` is off in the studio (`include/midigenesis/orchestration/llm_song_plan.h:431-432`). `AiSongFlow::onReply` knows
only a repair (`src/gui/ai_song_flow.cpp:223`).

**RP-526.** Finished: transcripts are off by default (`include/midigenesis/qt/studioprefs.h:33`), and what each route sends is listed in
`what-each-ai-route-sends.md`. Confirmation for other people's material: MG-4036. Open for research, not for the program: how much personal
content a request holds. What held-back content costs in quality needs paid calls, so it is a question for the owner.

**RP-529.** Finished: counts without a report from the provider are marked, and one last turn without tools exists (RP-469, closed). Growth
of the input: MG-1375 AC-1. Rates of cut answers: MG-2649 AC-3 and MG-2648 AC-4, by kind of call, not by provider. Limits from
measured lengths and shares in cost units need new paid comparisons. Not worth building now.

**RP-594.** `persistentAudit` is set by no product code on main. The project's row keeps one model name, no time and one sum for all
input (`src/workspace/provider_audit.cpp:92`, `:109`). These have ids. "Tested ability before the first real request" is MG-1361 AC-3.

**RP-596.** Consent text of Claude Code: MG-4001, and MG-4374 must come first, as the lead's list says.

**RP-597.** Finished: MIDI and its data from one take after a break (MG-3524, passed); a lost answer is not sent again
(`tests/core_standalone/role_loop_resume_check.cpp:247`). Waiting: a late result is not applied (MG-1307), a change is applied once (MG-2450),
the failed attempt stays visible beside the retry (MG-1627, MG-2449 AC-2). One real repeat was found after the item was written:
Claude Code repeats by itself (MG-4369).

**RP-598.** Finished: parts are kept and the rest is listed (MG-1631, passed); an edit that changes nothing has its own refusal
(`ai.verb.no_op`, `include/midigenesis/ai/verbs.h`). Complete, incomplete and not checked: MG-3959.

**RP-740.** Finished: abilities are called "declared, not probed" (`docs/guides/ai-composer.md:705-711`), which the acceptance allows.

## Method check: the opposite argued for three items

Drawn with seed 1224: RP-468, RP-526, RP-596.

| Item | The opposite, argued | What changed |
|---|---|---|
| RP-468 | "MG-4325 covers it." It names one route and neither cost nor words | Verdict stays; sentence added |
| RP-526 | "Finished: a setting without notes exists." No window offers it, and the command that has it cannot send | Verdict stays; sentence for MG-1227 added |
| RP-596 | "Imported text is safe since MG-3551." True for names and roles, false for the chart text of the AI verbs | Changed from "waits" to "new id" (T3) |

## Outcome lines for the ledger

- RP-283: 4 of 21 open paths fixed (MG-3913, MG-3914); waits for MG-4355, MG-3505, MG-2971, MG-3990 and new ids for T1 and T2
- RP-468: waits for MG-4325 (reserved) with one sentence on cost, words and Generate > Compose
- RP-526: part finished (transcripts off, list per route); waits for MG-3993, MG-3992 or MG-4303, MG-3991, MG-1227, MG-4036
- RP-529: part finished; waits for MG-1374 (with a sentence on thinking), MG-1375, MG-2648, MG-2649, MG-3515, MG-3516
- RP-594: waits for MG-3994 or MG-4207, MG-3995, MG-2237 AC-2, MG-1361 AC-3
- RP-596: waits for MG-4001, MG-4323, MG-3863, MG-3992 or MG-4303, MG-2537 and a new id for T3
- RP-597: part finished (MG-3524, no resend); waits for MG-3990 AC-3, MG-4369, MG-1307, MG-1627, MG-2449, MG-2450
- RP-598: part finished (MG-1631); waits for MG-3959 and a new id for T4
- RP-740: part finished (declared, not probed); waits for one sentence in MG-3990 and a new id for T5

## Not checked

- No build, test or command was run. "Passed" is the state in the engineering ledger. No request log or stored answer was opened.
- Branches: names of all; commit titles of seven; code only of `feat/mg-4207-session-audit-stored` (the record layer and its guide text).
- "No caller" rests on a word search for the function name in `src/`, `include/` and `tools/`.
- Ids were searched by word (missing section, resume, renew, probe, first token, latency, uncertain, duplicate, LM Studio, retention,
  thinking, truncation, comment, scope, idempotent and others). An id with quite different words could be missed.
- Whether a comment in a chart really misleads a model was not tried; it would need a model.
- One search was given the folders `src`, `include` and `tools` instead of the filtered list of names. Its output showed no closed file.

## Second reading (research lead, 2026-12-23)

Read again on main c5a5429958, and right: the test compares the guide with `resilientRetryPolicy()`; the default of
`maxRateLimitRetries` is 2; the shared pipeline sets it to 0; `factory rerun` asks nothing; the AI verbs send the chart text as it is
and without a standing text; kept thinking is not counted in the estimate. `sendWithLocalFallback` and `precheckPlan` appear only where
they are declared and defined, so nothing calls them. Not read again: the branches, the other failure paths, T4 and T5.
