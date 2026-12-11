# Steer 13 input S2: MIDI lane results so far (process facts only)
n> Research note (2026-12-10): written before rulings §27; plan16k now runs at a 75.00 USD per-song bound as batches M6a/M6b (mw7 5af71ffb, mrun7 328b78ed).
> Research note (2026-12-10, rulings §36): T1's interval in section 2, "(0.208, 0.420)", is Newcombe method 8 (plain phi). Method 10 gives (0.203, 0.423). The verdicts do not change.

Status at 2026-12-10 10:14 EST. Exploratory MIDI lane, engineering share, **not evidence**. Sources:

- run logs `C:/GIT/MidiGenesis-out/midi/{M0,M1,M1c-1..10,M2,M3,M4,M5a,T1,T1b}-run.log`, out-repo backup cc518263;
- research/paper ec5c4bf0a: `docs/lab/research-review-audit/` t1-report.md (2d3384181), t1b-protocol.md (cc00354b1),
  midi-lane-studies-protocol.md (ec5c4bf0a, A1-A8), rulings-2026-12-10.md (d111ce2f0, §1, §1b, §1c, §4b).

Only the logs' per-song process fields (rc, plan status, calls, max_tokens, tool_calls, charged USD, minutes) were read.
No MGL, song or metric value was opened.

## 1. M0-M4 on the frozen build (3190b5597, wrappers mw2 then mw4 a59a092d)

The END lines' "songs 0" is a driver counter bug. The lead's append-only CORRECTION lines in M3/M4-run.log (09:51 EST)
say `laneproc()` in ks.sh resets the shared shell variable `n`. The counts below come from the per-brief lines.

| Batch | Seeds | Attempts | rc 0, plan proposed, committed | rc 3, plan at 8192 output limit | rc 3, plan refused | USD |
|---|---|---|---|---|---|---|
| M0 | 1 | 2 | 2 | 0 | 0 | 1.416 |
| M1 + M1c-1..10 | 1-3 | 30 | 24 | 6 | 0 | 17.382 |
| M2 | 1-3 | 24 | 17 | 7 | 0 | 13.399 |
| M3 | 4-5 | 40 | 29 | 9 | 2 | 21.827 |
| M4 | 6-7 | 40 | 28 | 9 | 3 | 22.197 |
| **All** | | **136** | **99 (73%)** | **32 (24%)** | **5 (4%)** | **76.222** |

How the two failure kinds look in the log:

- **"8192" failure.** `plan provider_failed`, calls 1, max_tokens 1, about 0.1843 USD each. The single plan request
  ran into the 8192-token output limit, and no repair was possible.
- **"Refused".** `plan refused`, calls 2, max_tokens 0, 0.27-0.30 USD. The plan stayed invalid after its one repair
  turn. That is the same pattern as P011/P025 in midi-tooluse-traces.md:212.

Every rc 3 was logged "not resent". uncertain and dwr were 0 on every song.

## 2. T1, T1b, plan16k, T2

- **T1 (done; t1-report.md).** 120 cells, 60 pairs, 27.879 USD.
  - The tools arm accepted 54/60 and the direct arm 35/60. Paired difference **+0.317**, 90% Newcombe (0.208, 0.420).
  - Tools USD per accepted plan was 0.393 against 0.190 for direct (2.07x).
  - 5 tools cells hit `tool.loop_limit`.
  - Frozen verdict: "limit 6 still binding" (rule a failed; rule c failed narrowly at 2.07 > 2.00).
  - All 25 direct failures were validator-visible MGL errors after one repair. 20 of them were
    `mgl.sem.unknown_reference`.
- **T1b (running; t1b-protocol.md, deviation item 44 ff66d7140, mw5.2 fa944a6c).**
  - L1 (@6, seed 4, medium) ended at 10:13:29 EST with rc 0 and charged 11.493 USD. The study cap is 120.00 from
    S0 104.100844.
  - L1's outcome counts are in the log, but they are deliberately not used here. The protocol forbids an interim look
    (midi-lane-studies-protocol.md §1), and T1b's estimand is paired across lines.
  - L2-L6 have not started.
- **plan16k (M5a): blocked, not run.**
  - Ruling §1 allows plan16k only with `--max-tokens 16000 --plan-max-tokens 16000`, and only if the dry-run
    W <= 47.00.
  - M5a's first song (10:13:33 EST) had W = 71.414 against 46.70 at 8192. The binary refused it (rc 3), and nothing
    was sent.
  - W rises because `--max-tokens` also sizes the 32 role calls' worst case and the song's cumulative output limit
    (ruling §1, budget.cpp:174, :407-408).
  - Under ruling §1, plan16k as specified cannot run on the frozen build. The lead stopped it by hand (instruction
    206660e69), and it needs a new ruling.
- **T2 (not started; A3-A8).**
  - Reserve build 8555d5e46, 2x2 design: role tokens {400, 1500} x role turns {4, 8}, with
    `--session-output-tokens 32768` in every cell, run one stream at a time.
  - Pinned so far: wrapper mwt2 759b4d30, driver t2run 068667a9, deviation item 43 (64c2a9900).
  - Still needed: row 1's logged dry-run W. Its placement after plan16k is now open.

Engineering spend: 76.222 (M) + 27.879 (T1) + 11.493 (T1b L1) = 115.594 USD. This matches the engineering S at
T1b-L1 end.

## 3. What has been learned about making better songs (process only)

1. **The plan length limit is the largest single loss.**
   - 32 of 136 attempts (24%) died on the 8192 plan output limit, and none of them got a repair.
   - The losses cluster by brief. funk-1 failed 7/7, gospel-1 7/7, waltz-1 5/7, cinematic-1 4/7 (plus 1 refused) and
     dnb-1 3/7. These five briefs account for 26 of the 32.
   - So the limit is brief-driven, not random: more seeds will not rescue those briefs. A bigger plan budget might, but
     the coupling in §2 blocks it on the frozen build.
   - The stage-2 traces (medium effort) had no 8192 stop (midi-tooluse-traces.md:222-223). The M batches run at high
     effort, so effort is a likely co-factor. This is not tested.
2. **Refusals are rare and cheap.**
   - 5/136 attempts (4%) were invalid after one repair, at 1.40 USD in all.
   - In T1, validator feedback in a tool loop turned 20 direct failures into accepted plans. That points at a
     validator loop on the plan rather than more one-shot repairs.
3. **Tool loop limits bind on both surfaces.**
   - Bench: 5/60 tools cells stopped at 6 iterations (T1). T1b now tests 12.
   - Songs: a committed song averages 22.6 provider calls, 41.2 tool calls, 5.6 max_tokens stops and 1.0 failed role
     loop.
   - In the traces, the max_tokens stops are role answers cut at 400 tokens mid-tool-call: 70 of 73
     (midi-tooluse-traces.md:218-224). T2 is the test of 400 to 1500 and 4 to 8 turns.
4. **Cost per song is low and predictable. The worst-case bound is not.**
   - A committed song costs 0.696 USD on average (mean of 99, 68.93 USD) and takes about 1-2 minutes.
   - Including the failed attempts (7.30 USD, 9.6% of spend), it is 0.770 USD per committed song.
   - The dry-run worst case is 46.70 per song, about 67x the actual cost. At 16000 it is 71.41.
   - Caps sized on W, not the actual cost, are what blocked M0's first attempt (cap 2.40) and now plan16k. The same
     pattern split T1 into seed halves (A2, W 405.23).
   - Money is not the binding constraint on better songs. Plan length and role answer length are.

## Open questions for ChatGPT

1. Plan16k is blocked because `--max-tokens` couples the plan limit, the role worst case and the session output limit.
   Which is better:
   - (a) a per-song bound for plan16k at about 72 USD on the frozen build;
   - (b) running the five plan-limit briefs on the reserve build with a decoupled plan limit;
   - (c) dropping plan16k and recording the 26 brief-clustered losses as a known limit?
2. The 8192 failures cluster in five briefs. Should the MIDI lane stop spending seeds on them (0.184 USD each, certain
   loss) until a plan-budget change exists, or keep them as a stable failure baseline?
3. With T1 showing +0.317 acceptance from a validator tool loop on the bench, is it worth a Round 8 item to put the
   same validator loop on the aisong plan step (today it has one repair), measured by plan-refused and
   plan-limit rates?
4. Should dry-run worst-case sizing use an empirical bound (for example a high quantile of actual per-song cost)
   instead of the theoretical W, given W/actual of about 67x? How should the risk of an uncertain request be kept
   bounded if it does?
5. Is high effort a cause of the 8192 plan stops? If so, would a small medium-vs-high plan-only probe on the five
   briefs be a better use of budget than plan16k?
