# B6. Plan-token failures in the frozen MIDI batches M0-M4

Scope: C:/GIT/MidiGenesis-out/midi, batches M0, M1, M1c-1..M1c-10, M2, M3, M4 (wrapper mw4 a59a092d, label
"MIDI lane, engineering share; not evidence"). Process fields only: result.json `plan.status`, `plan.failure_code`,
`plan.provenance` (attempts, repairTurns, input/output tokens), `wire.results[]` (stop_reason, output_tokens,
charged_usd, wall_ms, utc), `seed`, `effort`, `max_tokens`, `final.committed`, the `key_ring.active` field of the
per-song before-*.json snapshots, and the *-run.log lines. No MGL, song content, brief text, notes or metric values
were read. M5a (plan16k, refused at dry run, nothing sent) and the T-lanes are out of scope.

## 1. Counts verified

| Batch | Attempts | Committed | Plan stopped at 8192 | Plan refused |
|---|---|---|---|---|
| M0 | 2 | 2 | 0 | 0 |
| M1 | 2 | 2 | 0 | 0 |
| M1c-1..10 | 28 | 21 | 7 | 0 |
| M2 | 24 | 17 | 7 | 0 |
| M3 | 40 | 29 | 9 | 2 |
| M4 | 40 | 28 | 9 | 3 |
| **Total** | **136** | **99** | **32** | **5** |

- 136 attempts (137 result.json files; M0/preflight has no plan and sends nothing).
- All 136: model claude-opus-5-5, command aisong, effort high, max_tokens 8192, mock false, key-2 active.
- 99 + 32 + 5 = 136. Every non-committed attempt is one of the two plan classes; no song failed after its plan.
- The 32 stops all have: one plan call, `stop_reason` max_tokens, output_tokens exactly 8192, repairTurns 0,
  `plan.status` provider_failed. They carry two different failure codes for the same stop:
  `provider.max_tokens` 18 and `response.truncated` 14 (see §7).
- 26 of 32 are on five briefs: gospel-1 7, funk-1 7, waltz-1 5, cinematic-1 4, dnb-1 3. Confirmed.

## 2. Stop rate per brief and per effort

Effort: every attempt ran at effort high. There is no second effort level in M0-M4, so no per-effort comparison
is possible from this lane. The overall rate at high is 32/136 = 23.5% of attempts.

| Brief | Attempts | Stops | Rate | Refused | Committed | Completed first-call plan tokens (min / median / max) |
|---|---|---|---|---|---|---|
| gospel-1 | 7 | 7 | 100% | 0 | 0 | none observed |
| funk-1 | 7 | 7 | 100% | 0 | 0 | none observed |
| waltz-1 | 7 | 5 | 71% | 0 | 2 | 5420 / 5953 / 6487 |
| cinematic-1 | 7 | 4 | 57% | 1 | 2 | 7502 / 7777 / 8043 |
| dnb-1 | 7 | 3 | 43% | 0 | 4 | 7422 / 7788 / 8075 |
| chiptune-1, latin-1, rnb-1, techno-1, folk-1, jazz-1 | 7 each | 1 each | 14% each | 0 | 6 each | max 6794, 6437, 8071, 8149, 6993, 7663 |
| lofi-1, pop-1 | 5 each | 0 | 0% | 0 | 5 each | max 6039, 6747 |
| house-1, trap-1, rock-1, synthwave-1 | 7 each | 0 | 0% | 0 | 7 each | max 8139, 8128, 7228, 5810 |
| idm-1, reggae-1 | 7 each | 0 | 0% | 1 each | 6 each | max 6640, 6708 |
| ambient-1 | 7 | 0 | 0% | 2 | 5 | max 7856 |

- Five briefs: 26/35 stops (74%). The other 15 briefs: 6/101 (6%).
- Two briefs never produced a plan under 8192 in 7 tries. Rerunning them at 8192 is wasted spend.
- waltz-1 is bimodal: two plans finished well below the limit (5420, 6487), five ran past it.
- cinematic-1 and dnb-1 sit at the edge: their completed plans are 7422-8075, so their stops are likely just over.

## 3. Plan output tokens: stopped vs completed

- Stopped: 32 calls, all exactly 8192 (right-censored; the true length is unknown and is at least 8193).
- Completed first plan calls: 104. Min 3857, p25 5517, median 6064, p75 6747, p90 7740, max 8149.
- Completed plan calls including the 22 repair turns: 126. Median 5987, p90 7614, p95 7979, max 8149.
- Histogram of completed first calls (500-token bins): 3500: 1, 4000: 3, 4500: 7, 5000: 15, 5500: 21, 6000: 18,
  6500: 20, 7000: 5, 7500: 8, 8000: 6.
- How close completed plans came: 14 at or above 7500, 9 at or above 7800, 6 at or above 8000, 3 at or above 8100.
  The closest was 8149 (43 tokens short). The six plans at or above 8000 came from six different briefs
  (techno-1 8149, house-1 8139, trap-1 8128, dnb-1 8075, rnb-1 8071, cinematic-1 8043).
  So 8192 cuts into the upper tail of the whole distribution, not only the five hot briefs.
- Repair turns (second plan call after a validator rejection) were never truncated: 22 calls, 4286-6647 tokens.
- Wall time: a stopped plan call took 67-80 s (median 75 s); completed first plan calls had a median of 52 s.
- Plan input tokens are flat (about 5110-5130 per first call), so the length of the request does not explain stops.

## 4. Clustering by seed, time and key

- Seed: stops per seed 1..7 are 4, 4, 6, 5, 4, 6, 3 (of 18-21 attempts each). No seed pattern.
- Batch/time: stop share is M1c 7/28 (25%), M2 7/24 (29%), M3 9/40 (23%), M4 9/40 (23%), spread over 05-06 h and
  11-14 h UTC. The 05 h UTC peak (6 stops) is M1c-3 (funk-1 only) and M1c-5 (gospel-1 only), single-brief batches.
  No time or provider-drift pattern beyond the brief.
- Key: all 136 songs ran on key-2 (before-*.json `key_ring.active`). No key effect can be tested; none is suggested.
- Conclusion: stops cluster by brief, and nothing else in the process fields explains them.

## 5. Cost of failed attempts

| Class | n | Charged USD | Per attempt |
|---|---|---|---|
| Plan stopped at 8192 | 32 | 5.897764 | 0.184268-0.184352 |
| Plan refused after one repair turn | 5 | 1.398660 | 0.267-0.299 |
| Failed total | 37 | 7.296424 | |
| Committed songs | 99 | 68.925200 | mean 0.696 (0.547-0.908) |
| All attempts | 136 | 76.221624 | |

- Failed attempts used 9.6% of the lane's charge and produced nothing. A stop costs about 26% of a committed song.
- Per committed song the effective cost is 76.22 / 99 = 0.770 USD, against 0.696 if every attempt had committed.

## 6. What plan length would have been needed

- Observed lower bound: every stopped plan needed at least 8193 output tokens. The data give no upper bound,
  because the 8192 replies were cut and their full length was never seen.
- Indirect signs only: cinematic-1 and dnb-1 complete at 7422-8075, so their stopped plans are probably only a little
  over 8192. gospel-1 and funk-1 never completed, so their need could be anywhere above 8192. waltz-1 ran past the
  limit in 5 of 7 tries while its two completions were near 6000, so some of its plans run much longer than its
  typical length.
- 16000 (plan16k) is about twice the current limit and 1.96 times the longest completed plan. If plan16k removes
  every stop, the lane's commit rate would move from 99/136 (73%) to at most 131/136 (96%), the rest being refusals.
- A truncated plan at 16000 would cost about 0.36 USD (twice 0.184), so failures at 16000 are dearer.

## 7. Relation to plan16k (rulings §1, §1b, §1c, §27)

- plan16k sets `--max-tokens 16000 --plan-max-tokens 16000` (rulings §1). The pair must match because
  `--max-tokens` also sets the song's cumulative output limit (`ps.limits.maxOutputTokens`), and a 16000 plan
  under an 8192 cumulative limit is refused unsent. So plan16k also changes the role-call budget and is a song
  configuration, not a plan-only change. Its songs are labelled and never pooled with the 8192 batches.
- §27: M5a's first song was refused at dry run (worst 71.41 USD against the S + 47.00 bound); nothing was sent. The
  bound for plan16k became S + 75.00. M6a (first brief, seed 8) and M6b (briefs 2-20, seed 8) are pending.
- What plan16k can show: one song per brief at seed 8. For the five hot briefs that is five plans. It can show
  whether 16000 is enough for them, and it records the true full plan length for each completed plan, which fills the
  gap in §6. It cannot give a rate: one seed per brief is too few for that.
- What plan16k cannot show: whether the gain comes from the plan limit alone, since the cumulative role budget moves
  with it.

## 8. Engineering-facing conclusions

1. **Separate the plan limit from the cumulative song limit.** The plan request should have its own output limit
   that the budget layer checks on its own, so the plan can be raised without changing role calls. This removes the
   pairing rule of rulings §1 and lets a plan-only test be run.
2. **Limit: 16000 for the plan call is the smallest change likely to remove most failures.** It covers every
   completed plan with 1.96x headroom and very likely the cinematic-1, dnb-1 and single-stop cases (13 of 32 stops,
   on briefs whose completed plans were all at or below 8149). gospel-1, funk-1 and waltz-1 (19 stops) are unknown
   until M6b reports their full lengths. Set the final limit from M6b: at least 1.25 times the longest completed plan
   observed, rounded up.
3. **Continuation instead of failure on a max_tokens stop.** Today a cut plan ends the song at once
   (`provider_failed`, no repair, no continuation). One bounded continuation turn that asks the model to finish the
   cut reply (cost reserved before sending, logged as its own attempt, never resent automatically) would rescue
   plans just over the limit without raising the ceiling for every song. A split (sections first, then details per
   section) is the stronger fix for briefs like gospel-1 and funk-1 if M6b shows they run well past 16000.
4. **A validator loop on the plan step already exists; a second repair turn is weakly indicated.** 22 first plans
   were rejected by the validator; one repair turn rescued 17 (77%) and 5 were refused. A second repair turn could
   rescue some of the 5, at about 0.10-0.15 USD per extra turn. This is a separate class from truncation: a cut
   plan is not a validation problem, and the validator loop does not see it today.
5. **One failure code per stop reason.** The same provider stop (`stop_reason` max_tokens at exactly 8192) is
   recorded as `provider.max_tokens` 18 times and `response.truncated` 14 times. The split follows the brief
   (cinematic-1 always truncated, waltz-1 and dnb-1 always max_tokens, gospel-1 and funk-1 mixed), so it likely
   depends on how far the cut reply parses. Reports and acceptance rules should not have to merge two codes.
   Record the provider stop reason first and keep the parse result as a second field.
6. **Do not rerun gospel-1 or funk-1 at 8192.** 14 of 14 stopped; each rerun costs 0.184 USD for nothing.

## 9. Proposed acceptance test for the Round 8 fix

Offline (CTest, mock provider only, no spend; mocks never count as real models):

- A1. A scripted provider returns a plan reply with stop_reason max_tokens at the plan limit. Expect: one failure
  code (`provider.max_tokens`) whatever the cut text parses to; the stop reason, plan limit and plan output tokens
  are in result.json; no automatic resend.
- A2. With plan limit 16000 and role limit 8192, the budget layer sends the plan request (not refused unsent) and
  still refuses a role request that would cross the role limit. Dry-run worst case uses the plan limit for the plan
  calls and the role limit for role calls.
- A3. If continuation is added: a cut plan gets exactly one continuation turn; its cost is reserved before sending;
  the joined plan goes through the existing validator; a second cut fails with `provider.max_tokens`; the
  continuation is logged as its own attempt in `plan.provenance`.
- A4. Validator repair count is a setting; with it at 2, a plan rejected twice is refused, and one accepted on the
  second repair is proposed with repairTurns 2.

Live check (only under an owner-approved cap and the MIDI lane rules; not evidence):

- L1. Rerun the five hot briefs (gospel-1, funk-1, waltz-1, cinematic-1, dnb-1) at 3 seeds each with the fixed build.
  Pass if at most 1 of 15 plans ends on an output-token stop, and every completed plan's full output tokens are
  recorded. Report the maximum plan output tokens per brief; the shipped plan limit must be at least 1.25 times the
  overall maximum.
- L2. The other 15 briefs at 1 seed each: no plan output-token stop.
- Report L1/L2 apart from M0-M4 and plan16k, never pooled.
