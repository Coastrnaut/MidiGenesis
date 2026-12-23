# Can X3 and X4 run on batch P?

**Since 2026-12-23 the page to work from is `x3-x4-start-sheet.md`.** It corrects three points here: this build sets no limit for repeats, a usage limit ends the batch, and `limit_reached` is a length cut too.

Research group R47, 2026-12-22 (EST). Nothing was sent, no product program was run, no frozen file was edited.

**Answer: yes, but not yet.** Batch P sends the same request text as 954f71a85c, and it is the better base, because it
really passes `--effort high`. Before the first send it needs all of these:
- a product dry run (`factory plan`) that confirms the pin rows below, and research's diff of the new plans;
- the addendum below, dated and added to the protocol;
- **new owner consent to the new plan hashes. Nothing goes out without it;**
- the weekly reset. **Nothing goes out before Thursday 24 December, 16:00 EST.**

## What was compared
- Old: 954f71a85c (2026-12-19). New: fb5dd0b012, batch P (gate MG-1807/20261222T231028Z, 4,054 of 4,054 tests).
- File names were listed first and holdout paths left out. Then the diffs on the send, read and score path were read.
- Protocol lines (`L…`) are lines of `x34-version-5.6-2026-12-22.md` (sha256 6ba76f1c…): the frozen text plus all addenda.
- Paths: `ai/` is `src/ai/factory/`, `prov/` is `src/ai/provider/`. Line numbers are at fb5dd0b012 unless marked "954".

## Differences that change the study

| # | Difference | Where | Effect on X3 and X4 |
|---|---|---|---|
| 1 | Effort is now sent (MG-3915). On 954 the plan said "high", but the program left it out | 954 `prov/claude_cli_args.cpp:131-137`; now `:167-174`, `src/qt/cli_studio_route.cpp:245`, refusal at `src/cli_ws/factory_host.cpp:85-91` | The model gets another setting than it would have on 954. The plan hash does not show this. Time and cost may rise |
| 2 | A chart whose note is played early on a section's first beat now builds (MG-4037) | 954 `src/mgl/chart_expand.cpp:533`; now `:408-410`, `:552-556`; `chart_codes.cpp:121` | Such a reply failed on 954 and can pass now. This touches the main result of both studies. The old replies in X3 must be checked with the same program |
| 3 | Weekly stop is 100%, was 79% (MG-3907) | `include/midigenesis/ai/cli_send_guard.h:25`, `ai/factory_run.cpp:135` | Stop rule 2 says 79% (L63). L960 says the program's own stop holds unless the owner decides otherwise |
| 4 | A complete reply is kept when the program had to be ended at the wall limit (MG-4067) | `src/qt/claude_cli_provider.cpp:37-42`, `:97-110` | 954 recorded "uncertain", P records "replied". See ruling 2 |
| 5 | Usage can be read automatically (`--auto-usage`, off by default) | `src/cli/factory_batch_cli.cpp:61`, `ai/factory_run.cpp:103`, `:137` | Changes the procedure, not the request. With a weekly-only plan the five-hour pause does not apply |

## Harmless differences
- New record fields: run id, build and gate reference, pinned model (`ai/factory_run.cpp:605-608`, `:711`, `:771`). They
  are not in `run.json`, so the plan hash is unaffected.
- Live status text, `factory takes`, and other new commands.
- Identical files on both commits: prompt, brief, cell and arm code; stream reader; joining; post step; CLI flags and
  start checks; chart reader, check and MIDI writing; the judge; `studio chart check`.

## Unclear, or already open on 954
- **Joined replies need care.** `reply.txt` holds only the CLI's final text. The joined text is in `joined.txt`
  (`ai/factory_run.cpp:741`, `:753`). `factory record from-cell` copies only `reply.txt`
  (`src/orchestration/factory_from_cell.cpp:140`, `:326`), so it would check the wrong text for a joined cell.
- **The same command may refuse X3 cells.** It rebuilds the prompt from the pool brief (`:167-178`) and has no code for
  the stored briefs that X3 sends. From reading only.
- **A reply cut at the output limit is recorded as ok** if it has any text (`ai/factory_run.cpp:169`). The fix, MG-3912, is
  pending and not in batch P. See ruling 3.
- **Batch P has only the old joining rule.** MG-4182 and MG-4199 are pending and not in it. More replies may be held.
- **MG-4067 is in batch P's code**, but main's ledger still says "pending".

## What is not known about time and cost
- **No finished send with Opus 5.6 and effort "high" really passed was found.** Time and cost at that setting are unknown.
- The worst case per cell (1.193 funk, 2.318 industrial) and the estimate of 75 USD-eq (L952) come from Opus 5.5 sends. The
  F200 ones on record had "high" in the plan but not on the command line. **So the worst case has no support here.**
- For scale only: 355 finished funk replies from 5.6 with effort "max" passed had a median of 2,098 s and 5.15 USD-eq, and
  32 took more than 3,600 s. "High" is another setting; this does not predict it.
- If cells cost more than planned, a cap can bind. That arm then ends, and its other cells are "not run" (L334).

## Reading the send records (added 2026-12-23)
From the lead's message about batch Q. The cap's field was read on main by research.
- **Safety stop or limit:** count one only when `safety_stop`, `limit_text`, `stream.error_key` or `stream.limit` holds a
  value. In batch Q's records these keys are also there, as null, for every normal reply.
- **Cost:** use `cost_usd_eq`, or `stream.cost_estimate_usd`. `bench.estimate_usd` is null even when a cost was reported.
- The spending cap adds up `cost_usd_eq`, and takes the worst case per cell when it is missing (`src/ai/factory/factory_run.cpp:318-325`).

## Batch Q compared with batch P (added 2026-12-23, by reading only)
Compared: fb5dd0b012 (P) with 2545c2dbc6 (Q, before its gate). Nothing was built, run or sent. **Q sends what P sends and is the
better base, once its gate has passed.** The table above stays valid for Q.

**Unchanged:** the code that makes the plan and the request, the Claude Code flags, the chart reader, the chart check, MIDI writing and
the judge. So the plan hashes in the pin rows should also hold on Q, **if the arm files stay as they are.** The dry run must show it.

| New in Q | Where (at 2545c2dbc6) | What it means for X3 and X4 |
|---|---|---|
| Without `allow_continuation` in the arm file, the program ends a reply that Claude Code goes on with after the output limit. It is held as `factory.cli_continued` (MG-3912) | `src/ai/factory/factory_spec.cpp:83`, `src/qt/factory_cli_route.cpp:32`, `src/qt/claude_cli.cpp` | **One choice, before the plan.** See below |
| A reply cut at the output limit is held as `factory.reply_truncated`, no longer "ok" | `classify` in `factory_run.cpp` | This is ruling 3, now in the program. The gap listed under "Unclear" is closed |
| A song stopped by Claude's safety check has its own class, is held and is never sent again unchanged. An answer from Claude Code's own second try is held too when the arm allows no continuation (MG-4119) | same file | Needs one line in the addendum: it is no song, stays in the denominator, and is counted per arm |
| A cell refused by a usage limit stays open. Only `factory rerun` sends it again (MG-4047) | same file | Agrees with L65-66: a rerun needs a dated amendment. The run itself goes on with the cells not yet sent |
| The approval names the login folder. With another `CLAUDE_CONFIG_DIR` nothing is sent (MG-3911) | `checkConfigDir`, same file | Approve and run with the same login |
| A limit of one model stops only that model's arms (MG-4047) | `factory_interleave.cpp` | No effect: all arms use the same model |
| `factory record from-cell` takes the joined text (MG-3912) | `src/orchestration/factory_from_cell.cpp` | Closes that gap. It still has no code for the stored briefs of X3; MG-4228 is for that |
| Waiting for the reset is an option, off by default (MG-3910) | `src/cli/factory_batch_cli.cpp` | Changes the procedure, not the request |

**The choice: leave `allow_continuation` out.** Research's proposal, for all four arms:
- A continued reply is then held and counts as no song. L297 asks for "first replies", and a continued one is not a first reply.
- The plan hashes stay the same, no reply has to be joined after the output limit, and one cell can't cost several times the limit.
- The price: a long song that would have been finished in a second reply counts as failed. How often that happens at effort "high" is not
  known. So its number is reported per arm; many such cells in one arm would be a limit of the test, not of the sheet.
- With it switched on, the plan hashes change and the joining rules of Q apply.

**How a reply cut at the length limit counts** (fixed before any send, added 2026-12-23):
- It is an outcome of its own, `cutoff`: the reply came, but reached the output limit. It is never listed as missing, not sent, refused or
  uncertain. This covers the product's classes `truncated` and `continued`.
- In the main figure it stays in the denominator and is not accepted, because the frozen text asks for complete first replies.
- The number of `cutoff` cells is given per arm, and every main figure a second time without them. If the two figures lead to different
  conclusions, the report says that the length limit decides the result, and draws no conclusion about the sheet.

**How many to expect.** Counted from the stored records, each song once, numbers only: with Opus 5.5 and "high" in the plan (but not
passed), 0 of 109 funk replies and 1 of 100 industrial replies reached 128,000 tokens (exact 95% upper bounds 3.3% and 5.4%). The longest
funk reply had 66,734 tokens; the industrial median was 80,890. With Opus 5.6 there are only three such replies, 27,397 to 37,575
tokens. **So research expects none or one among the 76 cells, most likely an industrial one.** That is a guess from other conditions: with
"high" really passed, replies may be longer. This holds for effort "high" only. At "max" most songs needed more than one reply, so the choice
would have to be made again.

**Addendum for Q:** use the text below with commit, folder and hashes of Q. Ruling 1 then covers only replies in several pieces
without a continuation. Ruling 3 reads the class `truncated` or `continued`. Add: "5. **Safety stop.** A cell with a value in
`safety_stop` is no song, stays in the denominator and is not sent again. Its number is given per arm."

## Pin rows (proposed)
Binaries: `C:/GIT/MidiGenesis-tmp/studio-fb5dd0b012`. Its SHA256SUMS were checked: all files match.

| Row | Value |
|---|---|
| commit | fb5dd0b012e49100939810d310d6db1741dccef4 |
| SHA256SUMS file | 1b60bb88fc94e3f58373fb7d760d49826490751c319d6eb29e7c7d80e7a500d2 |
| bin/midigenesis.exe | 5ccb79a6cc3afc23e083a45ceec8953c4cc1041c6ee193b2bb70df1923708c2d |
| bin/midigenesis_ws.exe | abf0e101b865523f66283b3d7d535898e058796fbb5731c9f133e07217d5d137 |
| model, effort, max_tokens, wall limit | claude-opus-5-6, high (passed), 128000, 3600 s |
| CLI version | 2.1.355 in the plan; read again and recorded per cell |
| X3 funk plan (24 cells, cap 36) | e91e6d627f296e7d95e9b5104f1cbe112c674d88378fd8d64370d8f5a81cd20a |
| X3 industrial plan (12 cells, cap 35) | b1771466f47760b37db57b0d6bc73af1c80c06fa62449287742749e44176db3d |
| X4 CHART 2 plan (20 cells, cap 30) | b77df471f2473ff71b05ee993c8b085f8d4673af4b074b2ba8a0f0d732b1f85d |
| X4 CHART 3 plan (20 cells, cap 30) | 1fdc35ccffe499095e309811280df171b9a59237cf87b3d7158cc82295c49b88 |
| arm files, same order | 92db26094d521b44f4eb6cb3526c244b42cacdb1efa527eebbffd015718f2d3f, 16de36960d6bd9f624298d88c08c6121313ce7900eba1c32e90c43735a65a48c, 5a54e66ec52955b1f288fae01369d04be517b901fd76aa1854881bc156553085, 77bdd3c1579b270b102f6fd8de2f254503cbebfbdb7c119b2627d224af8c6977 |
| x3-plan.json, x4-plan.json | to fill from the dry run |
| unchanged | X3 cells cb2ea0fa…, X4 cells 2e780afd…, order 9e7bc516…, pools, sheets, protocol d47fdcf8…, pin lock de5d01fc…, analysis script 8117388b… |

**The plan and arm hashes are computed, not confirmed.** A small script (`runs-47/plan_hashes.py`) first reproduced the four
recorded 954 plan hashes, then changed only the model and CLI version. The dry run must give the same values. They change
if the CLI version, protocol hash, pin lock, wall limit or a cap changes.

## Proposed addendum (NOT applied)

> **Addendum, [date and time EST]: X3 and X4 on batch P (research).** Written before any X3 or X4 cell was sent. It holds
> for every arm. The build is fb5dd0b012 with the pin rows above. Effort "high" is now really passed. The weekly stop is
> the program's own, 100%. Old and new X3 replies are checked with the same midigenesis.exe.
> 1. **Joined and held replies.** The main analysis takes the product's own record. A joined reply is judged like
>    any other reply: in X3 by mgchart-check/1 alone (L297), with export reported beside it; in X4 as L732 says. A held
>    reply counts as not accepted. Nobody repairs or joins by hand. Every main figure is reported a
>    second time with only the one-piece replies. Joined and held counts are given per arm. For a joined cell the text
>    checked is `joined.txt`, and its hash must equal the record's `joined.sha256`.
> 2. **Complete reply after the wall limit.** It is uncertain, not a song, and never resent
>    automatically (L68). Only the frozen text's own way stays open: a new dated amendment (L65-66). The record marks it
>    `send_identity.cell.reply_kept = complete_after_end`. The result is also reported with these replies counted, and
>    their number is given per arm.
> 3. **Stop at max_tokens.** This is not a complete reply, so it is no song, even where the record's class says ok. The
>    table step writes the status `cutoff` from the record; the analysis script and its input rule (L738) stay as they are. If the product continued the reply and the join passed, ruling 1 applies.
> 4. **Wall limit.** It stays at 3600 s for all arms and never changes after the first send. Time and cost at effort high
>    are unknown for Opus 5.6, so the cost worst case is unsupported. A limit that is too short would show up as uncertain
>    cells.

## Where a ruling met the frozen wording (decided 2026-12-22: the frozen wording wins)
The addendum above already has the decided text. The first rulings, and why they changed:
1. **Ruling 1, "exports and passes", for X3.** L297: "**Primary:** per dialect, the share of fresh first replies accepted by
   mgchart-check/1". X3's main result has no export condition, and the script tests none for X3 (line 55). X4 has one
   (L732). The first wording added a condition to X3. **Dropped.**
2. **Ruling 2, "never sent again".** L68: "It is never resent automatically". L65-66, on refused cells: "A rerun of any cell
   is a new dated amendment." The frozen text leaves a rerun by amendment possible; the first ruling closed it. **Dropped.** The
   rest of ruling 2 agrees with L67, which names a timeout as a failure.
3. **Ruling 3, "reads the stop reason itself"** (and the marks that rulings 1 and 2 need). L738: "Its input is a TSV built
   only from the run records' status, check and diagnostic fields." The stop reason is another field, although L316 and L517
   already report it. The script can stay as it is if the table step writes `cutoff`. **Done that way.**

Ruling 4 has no conflict (L363, L571). Two gaps are not conflicts, but need one line each:
- The script has no status "held". Proposed: write `invalid`, and give the held count beside it (L80-81 allow four reasons).
- "Only the one-piece replies" can mean two things. Proposed: joined replies count as no song and every cell stays in the
  denominator, as L298 asks. The product also marks a joined reply as not a first pass
  (`src/orchestration/factory_post.cpp:445`), while L297 says "first replies". The report should say so.

## What the owner must approve
1. The four new plan hashes, on Opus 5.6 and batch P, after the dry run confirms them. Earlier consent does not carry over.
2. Sending with effort "high" really passed, with time and cost unknown, under the same caps (X3 71, X4 60 USD-eq).
3. The weekly stop for X3 and X4: 100% as built, or the frozen 79%.
4. The start: not before Thursday 24 December, 16:00 EST, and after the funk sends (L960).

The usage readings (typed, or `--auto-usage`) are an operator choice to write in the runbook.

## Not checked, and where sources disagree
- All of this rests on reading code and records. No plan, check or export was run on batch P.
- The diff has over 7,500 files. Files off the send, read and score path were not read. CHART v1 (secondary) was not
  followed through every helper.
- The pin lock names build b236fb7b93, not 954f71a85c. 954 came in through later addenda (L876, L903).
- `research-x-plans.frozen.md` was not found on disk. Its hash is taken from the addenda and the plans.
- `x4-plan.json` still carries the label "P18". L752 says so and says the program hashes decide.

## The gated build: plan confirmed without sending (added 2026-12-23, 02:20 EST)

**The plans are ready on 5a4c65af3e. Nothing was sent.** This build passed its gate on 2026-12-23 at 02:13 EST. It differs from 2545c2dbc6, compared above, by one test file. So everything
said about batch Q holds for it, and the pin rows below replace those of batch P.

Research ran `factory plan` and `factory interleave --dry-run` with the programs in `MidiGenesis-tmp/studio-5a4c65af3e` (all files match its SHA256SUMS). The folders are new; the
approved ones for 954f71a85c are unchanged. **All four plan hashes and all four arm files equal the values calculated before.** No reply record was written.

| Row | Value |
|---|---|
| commit | 5a4c65af3e954d99858f479e159820eb8b6abd36 |
| SHA256SUMS file | d3015e1cc7c377bf38bda32ecf47c781a216d60bb0ae9454dc13cda1d56cec89 |
| bin/midigenesis.exe | 210ecea6957e54d25457de5829f9d6f7155c27f8b53141453ba30be340c4d600 |
| bin/midigenesis_ws.exe | 5564728a39666bd193be7a0b04a22a0825ac197665cc45de7e17e484417ef1ab |
| model, effort, max_tokens, wall limit | claude-opus-5-6, high (passed), 128000, 3600 s |
| CLI version | 2.1.355, also the one installed at the dry run; read again before the first send |
| X3 funk plan (24 cells, cap 36) | e91e6d627f296e7d95e9b5104f1cbe112c674d88378fd8d64370d8f5a81cd20a |
| X3 industrial plan (12 cells, cap 35) | b1771466f47760b37db57b0d6bc73af1c80c06fa62449287742749e44176db3d |
| X4 CHART 2 plan (20 cells, cap 30) | b77df471f2473ff71b05ee993c8b085f8d4673af4b074b2ba8a0f0d732b1f85d |
| X4 CHART 3 plan (20 cells, cap 30) | 1fdc35ccffe499095e309811280df171b9a59237cf87b3d7158cc82295c49b88 |
| x3-plan.json | 14908a9edd3c9eeafdcfbee6f61c758567e6ddbcf78eb9de1c0559b2c81ca65a |
| x4-plan.json | 35d9c80dfffb0f64ad7748f9a451abfe61d1f4e025ce3d04cdf2da63b869d177 |
| X4 order file | be4013e62f9c92709e2f14dade485ea08f136c0a3ad810c6276e2b866f93ce1a, order 9e7bc516… as before |
| arm files, cells, pools, sheets, protocol, pin lock | as in the pin rows of batch P |

- **Folders:** `MidiGenesis-tmp/f-programme/X3-plan-5a4c65af3e` and `X4-plan-5a4c65af3e`, each with its script and printout.
- **Compared with the approved plans:** the requests, briefs and system texts are byte-identical. In each `run.json` only the model, the CLI version and the arm's label differ.
- **Two old texts were corrected first:** `x4-plan.json` named the prototype P18 as its build, and `x3-plan.json` said that research's hashes were still missing. The plan hashes don't depend on them.
- **If the CLI updates itself before the send, the plan hashes change.** Then the dry run is repeated and the owner is asked again.

**Addendum for this build** (NOT applied; it goes into the protocol after the owner's consent and before the first send):

> **Addendum, [date and time EST]: X3 and X4 on the gated build 5a4c65af3e (research).** Written before any X3 or X4 cell was sent. It holds for every arm. The pin rows are those of the
> dry run of 2026-12-23. Effort "high" is now really passed. The weekly stop is [100% or 79%, as the owner decides]. `allow_continuation` is left out in all arms. Old and new X3 replies
> are checked with the same midigenesis.exe.
> 1. **Joined and held replies.** The main analysis takes the product's own record. A reply that came in several pieces without a continuation and was joined is judged like any other reply: in X3 by mgchart-check/1
>    alone (L297), with export reported beside it; in X4 as L732 says. A held reply counts as not accepted. Nobody repairs or joins by hand. Every main figure is reported a second time with
>    only the one-piece replies. For a joined cell the text checked is `joined.txt`, and its hash must equal the record's `joined.sha256`.
> 2. **Complete reply after the wall limit.** It is uncertain, not a song, and never resent automatically (L68). Only a new dated amendment could change that (L65-66). The record marks it
>    `send_identity.cell.reply_kept = complete_after_end`. The result is also reported with these replies counted.
> 3. **Reply cut at the length limit** (class `truncated` or `continued`). The table step writes the status `cutoff`. It stays in the denominator and is not accepted. Its number is given per
>    arm, and every main figure a second time without these cells. If the two figures lead to different conclusions, the report says that the length limit decides the result.
> 4. **Wall limit.** 3600 s for all arms, unchanged after the first send. Time and cost at effort high are unknown for Opus 5.6, so the worst case per cell is unsupported.
> 5. **Safety stop.** A cell with a value in `safety_stop` is no song, stays in the denominator and is not sent again. Its number is given per arm.

**The rules name.** The program calls today's check `mgchart-check/3` (CHART 2: `/4`, CHART 3: `/6`), while the frozen text says `mgchart-check/1`. Research takes "accepted" in the sense of the frozen text: no
error in the check. The report must name the rules version each record carries.

## Added on 2026-12-23, 07:39 EST (ruling 260): repeats by Claude Code itself

The addendum gets one more point:

> 6. **Repeats below the program.** Claude Code is told to send no failed request again (limit 0). Every cell's stream is searched for its repeat line. A cell with one is uncertain and counts as a failure of its arm, also when a reply came. The number is given per arm, and every main figure a second time with these replies counted. For the older 400 songs the number of such repeats is not known.
