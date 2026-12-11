# B4: analysis plans for T1b, T2, RR and protocol O (prepared before any outcome is read)

Draft by a research doc-only agent, 2026-12-10. Exploratory lanes only; none of this is RC1 evidence.

Sources read (research/paper): midi-lane-studies-protocol.md (T1, T2, A1-A8), t1b-protocol.md (B1-B2),
t1-report.md, rr-replication-protocol.md (C1-C2), midi-frozen-vs-optimised-draft.md (§5, O1-O6),
rulings-2026-12-10.md (§4b, §20-§33), listening-plan-owner-60min-draft.md, tool-use-pilot-feasibility.md (grep only).

Outcome-blindness. No run folder, log or result under C:/GIT/MidiGenesis-out was opened. Two process facts that touch
outcomes are already in the repo and were seen here; they are disclosed, and nothing below was chosen because of them:
- rulings §27: T1b L1 (medium, seed 4, @6) ended with 30 cells, ok 24, loop_limit 6.
- protocol O, O1: arm F (M3) has 29 rc 0 and 11 rc 3 lines (2 plan refused, 9 provider max-tokens stops).

Every rule below that is not quoted from a protocol is a proposal. Part 0 lists the ones that need a research ruling
before the outcome is read.

---

## Part 0. Ambiguities that need a research ruling BEFORE the outcome is read

Each item gives the problem, where it comes from, and a recommended default. Record the rulings as a dated section in
rulings-2026-12-10.md (protocols are not edited).

### All studies

**G1. Newcombe method 10: the exact computation (rulings §21 N1).**
- T1, T1b, RR say "paired Newcombe hybrid score method (Newcombe 1998, method 10)". O says "as published". §21 N1 drops
  the words "no continuity correction" and requires a re-check of research's own method-10 code against Newcombe's
  published rows before any T1b or RR interval is reported; a mismatch is corrected and disclosed in the analysis
  record.
- Open points to fix now:
  - (a) phi: plain phi = (AD - BC) / sqrt((A+B)(C+D)(A+C)(B+D)), with no continuity adjustment in its numerator
    (the adjusted numerator belongs to the corrected variant, method 11).
  - (b) phi when a margin is 0 (denominator 0, e.g. every cell of one arm accepted): set phi = 0, as Newcombe does.
  - (c) negative phi is used as computed (not truncated at 0).
  - (d) Wilson limits per arm at z for two-sided 90% (z = 1.644854), no correction.
  - (e) the golden rows: Newcombe 1998 Table II/III rows, including one row where methods 8 and 10 differ (§21).
- Also: T1's reported interval (0.208, 0.420) was computed before the N1 re-check. If the re-check finds a mismatch,
  T1's interval is recomputed and disclosed. RR-1 is judged against the corrected computation.
- **Recommended:** (a)-(e) as stated; run the golden check first and log the script sha256 and golden results.

**G2. Billing refusals rerun as attempt 2: which record is the cell (rulings §31, §32 updates 2-3).**
- §32 update 2 replaces "logged, not rerun" in every lane: a cell refused by a spend or credit HTTP 400 before any
  token is rerun as the same cell (attempt 2) after the key switch. A cell that failed after tokens is not resent.
- rr.sh, t1brun.sh and mrun7.sh resume on the same checkpoint and --out, so cells.jsonl may hold two records for one
  cell (attempt 1 refused, attempt 2 real). T2 writes attempt-suffixed folders (SUF, "-a2").
- **Recommended:** the cell's outcome is its last attempt that reached the model (non-zero tokens or a model answer).
  Earlier 0-token billing-refusal attempts are operational, counted and listed, never outcomes. If the last attempt is
  itself a 0-token billing refusal (all keys refused), the cell is operational missingness (excluded, sensitivity
  as failed). The dedupe key is (line, arm, prompt, seed) for bench and the t2-order row for T2.

**G3. "Provider-refused" in T1b and RR-1 (T1 §2 exclusions, T1b §7).**
- The frozen exclusion ("pairs with a provider-refused cell are excluded ... sensitivity counts it as not accepted")
  predates §32. It now covers only refusals that are not rerun.
- **Recommended:** "provider-refused" = a cell with no model output because the provider refused before answering and
  the cell was not successfully rerun (as P022 s2 in §20.6). A model answer that is a content refusal, a
  `response.tool_input`, `response.truncated`, `tool.loop_limit` or any invalid plan is an outcome (not accepted).

**G4. Cap stops and budget refusals inside a cell (T1b §4/§7, RR §3, O2, T2 A6).**
- A cell that ran out of its line cap mid-cell (a budget refusal on a later request) is not addressed by any protocol.
- **Recommended:** a cell whose final error is a budget or cap code (`budget.*`, cap refusal) is operational
  missingness: its pair is excluded from the primary and counted as failed in the sensitivity row. Cells never started
  because a cap ended the line are missing, not failed. Exception: T2's own `budget.tokens` session-total refusals of a
  role loop are outcomes under A4's widened failure definition (see T2-1).

**G5. USD source and booked vs billed (rulings §20.2, §31(c)).**
- cells.jsonl `usd` is cumulative across resumed bench lines (§20.2), and resumes are now expected after key switches.
- **Recommended:** per-cell USD from the wire log (or result.json `wire_log_totals.charged_usd` per line); a 0-token
  billing refusal is billed 0 and its booked worst case is reported beside it, labelled "booked at worst case,
  refused before any token, not billed". Cost rules (T1b (c), T2 USD rule) use billed USD.

### T1b

**T1b-1. Rule (a) threshold rounding.** "5% of those run" when fewer than 60 @12 medium cells run. **Recommended:**
round down, as T1's A2 did (1.5 -> 1).

**T1b-2. Rule (c) scope.** "USD per accepted plan at 12 ... over the medium lines": all cells of the medium lines, or
only complete pairs? **Recommended:** all run cells of L2+L3 (12) and L1+L4 (6), billed USD / status ok cells, with a
complete-pairs-only row beside it. If accepted = 0 for a limit, the ratio is not estimable and (c) fails.

**T1b-3. L1 aggregate already seen (§27).** Disclose that the L1 counts were seen before the plan was written. No rule
changes.

### T2

**T2-1. Songs with no role loops (primary denominator).** f = failed loops / role loops is undefined when a song has
0 role loops (for example a plan refused before roles; plan defaults are frozen in all cells). **Recommended:** f is
undefined for that song; a block with any undefined f is left out of the tokens estimand only and listed; it stays in
the loop_limit and approved-proposal estimands (h and approvals are 0, defined). Count such songs per cell.

**T2-2. What makes a block "complete".** "Only complete 4-cell blocks enter the paired analysis." Is a block complete
when all 4 rows have a final attempt that reached the model (any rc), or only when all 4 committed a song?
**Recommended:** complete = all 4 rows have an analysable final attempt under G2 (any rc, including plan refusal and
route failure after tokens). Committed-song status is the completion secondary, not a gate on the block. A row with no
analysable attempt (cap stop, time stop, all keys refused) makes the block incomplete.

**T2-3. Songs that fail after tokens (route failure, HTTP 5xx, timeout).** Not resent. **Recommended:** the song is
analysable; its role loops up to the failure count as recorded; a loop cut by the failure counts as failed only if it
ends in one of the A4 failure codes, otherwise it is left out of numerator and denominator and listed.

**T2-4. Field map.** The primary, the A4 additions (`budget.tokens` refusals, granted cap below the role cap) and
"approved proposals" need exact result.json field names at 8555d5e46. These were not checked here (that build is not
on research/paper). **Recommended:** the lead gives the field map from the code (file:line), research accepts it in a
dated line, before any T2 result.json is opened.

**T2-5. "Completed songs at 1500 >= completed songs at 400 minus 1 per 24".** With n complete blocks there are 2n songs
per tokens level. **Recommended:** tolerance = floor(2n/24) songs (1 at 12 to 23 blocks, 2 at 24), counted over complete
blocks; all-song counts reported beside.

**T2-6. Bootstrap implementation.** "90% percentile bootstrap over blocks (10,000 resamples, seed 20261209)" does not
fix the generator. **Recommended:** Python 3.12 `random.Random(20261209)`, each resample = `choices(blocks, k=n)`, the
three estimands computed on the same resamples in a fixed order (tokens, loop_limit, approvals), percentiles at the
5th and 95th by the nearest-rank rule. "Excludes 0" means both bounds strictly on the favourable side; a degenerate
interval [0, 0] does not exclude 0.

**T2-7. Driver and state changes.** t2run.sh d4c04da9 (§30) and 611ed183 (§32, FROW/SUF), and the hand reset of
t2-state.txt from 24 to 2 (§32). Not outcome rules, but the analysis must read attempt-2 folders for rows 3-24 and
treat rows 1-2 as first attempts. Confirm the suffix used ("-a2") before reading.

### RR

**RR-a. Pooled T1 + RR-1 estimate.** "Reported as descriptive only": with or without an interval? **Recommended:** one
pooled 2x2 over 120 pairs (seeds 2, 3, 31, 32), method-10 interval labelled descriptive, no verdict.

**RR-b. T1's decision rules (a)-(c) for RR-1.** RR §4 says "same estimand, method and fields as T1" and names only the
replication criterion. **Recommended:** the verdict is the replication criterion alone; T1's (a)-(c) values are
reported descriptively, without verdict words.

**RR-c. RR-1 cut.** RR §3: a line stopped by its cap ends the supplement. **Recommended:** if RR-1 is cut, analyse
complete pairs and report the cut (T1's rule); the replication criterion is still applied, with n stated.

**RR-d. Sample numbering.** C2 says arm samples are counted by sample number, not label. Fix the map now: A samples
6-7 = RR-1 direct seeds 31, 32; B samples 6-7 = RR-2 seeds 31, 32; C sample 4 = RR-3, C sample 5 = RR-5 (both aisong
`--seed 1`, told apart by line); D draw 3 = RR-4 seeds 21-30.

### Protocol O

**O-a. O-min variant record (O6).** The T0/T2 choice must be a dated line in the rulings file before the first O send.
None is there at §33. The analysis label and the contrast name depend on it. Research checks it exists before reading.

**O-b. Route failures after tokens in the primary.** "Complete = aisong rc 0 with a committed song." A transport
failure (HTTP 5xx/529, timeout) after tokens is then "not complete". **Recommended:** keep it as not complete (ITT) in
the primary for both arms, and add one sensitivity row that excludes pairs where either side ended in a transport
failure. Plan refusals and provider max-tokens stops are outcomes in both arms (O1).

**O-c. Asymmetric rerun rule F vs O.** O cells refused by a 0-token billing 400 are rerun (§32 update 2, §33); F (M3)
ran under the older "not rerun" rule. **Recommended:** before reading O, the lead lists from M3-run.log any F line that
was a 0-token billing or usage-limit refusal (process fields only). Such an F cell is operational missingness: the pair
leaves the primary and enters the sensitivity row as F not complete. If there are none, say so.

**O-d. rc 0 without a committed song.** Is rc 0 always a committed song? **Recommended:** completeness = rc 0 AND the
result.json song status is committed AND a .mid is listed in the index with sha256; any rc 0 without both is listed.

**O-e. Yield and key-5 rules (§33).** Pairs missing for "credit: yielded to registered lines" or key-5 dry are missing,
not failures. If O resumes later and the cell is rerun, the rerun counts (G2). State it before reading.

**O-f. O vs O-min order position.** O5: "O first in odd pairs of the fixed brief order". Odd by brief (1..20) or by
(brief, seed) pair (1..40)? The driver's order file decides. **Recommended:** take it from the pinned order file and
report completion by position (first vs second) descriptively.

**O-g. Guards that need a fixed reference.** "Length and section count within the brief's stated form" needs a table
of each brief's stated form (bars or seconds, section list) written from the 20 brief texts before any song is read.
**Recommended:** research writes that table from m-batch-briefs-v1.txt now (brief texts only).

**O-h. Listening draw (O4).** The seed for the 20-pair draw and the seed for the A/B order are not yet named, nor the
rule picking seed 4 or 5 when both pairs of a brief are complete. **Recommended:** name both seeds in a dated line
before the draw; one pair per brief by the seeded draw among that brief's complete pairs.

---

## Part 1. T1b: tools@6 vs tools@12 (frozen build, engineering share)

**Registered (t1b-protocol.md §5-§6, verbatim in substance).**
- Primary (medium): paired difference in acceptance, @12 minus @6, over complete medium pairs, 90% two-sided paired
  Newcombe hybrid score interval (Newcombe 1998, method 10). Accepted = `status == "ok"` (A1); the integer
  `accepted` field is not used.
- High replicate: the same estimand over the 30 high pairs, reported beside, not a decision rule.
- Secondary: `tool.loop_limit` cells per line; requests, repairs and tool calls per cell; USD per accepted cell per
  limit (charged USD of the limit's lines / its accepted cells); failure codes of failed cells, by count.
- Decision rules (medium): (a) at most 3 of 60 @12 cells at `tool.loop_limit` (5% of those run if fewer);
  (b) point estimate >= 0 and 90% lower bound > -0.05; (c) USD per accepted plan at 12 <= 1.25 x at 6.
  All hold: "12 supports a default change" (plus "not supported at high effort" if the high point estimate < 0).
  (a) fails: "12 still binding". (a) holds and (b) or (c) fails: "no gain per USD shown at 12". 9 rule: if 12 fails
  only (c), "12 not cost-effective; 9 untested".

**Unit and pairing.** Pair = (prompt, seed, effort) with a cell in both the @6 and @12 line: medium L1/L2 (seed 4),
L4/L3 (seed 5), 60 pairs; high L5/L6 (seed 4), 30 pairs. Both arms are claude-tools, `--repairs 1`.

**Method.** Method 10 at 90% (G1). Difference = @12 minus @6.

**Classification.**

| Event | Class | Basis |
|---|---|---|
| status ok | accepted | A1 |
| `tool.loop_limit`, `response.tool_input`, invalid plan, any model-answered failure | not accepted (outcome) | A1, G3 |
| 0-token billing/credit 400, then rerun | attempt 2 is the cell | §32 upd. 2-3, G2 |
| provider refusal before any answer, not rerun | pair excluded; sensitivity: not accepted | T1b §7, §20.6, G3 |
| budget/cap refusal mid-cell | pair excluded; sensitivity: not accepted | G4 (proposed) |
| line not run (cap stop, 22:30 stop) | missing; complete pairs analysed, cut reported | T1b §4, §7 |
| cell > 6.00 USD | counts as run; pause after line until GO file | B2 |

**Table shells.**

T1b-T1. Medium 2x2 (complete pairs)

| | @12 ok | @12 failed | Total |
|---|---|---|---|
| @6 ok | | | |
| @6 failed | | | |
| Total | | | |

Difference @12 - @6: ___ ; 90% interval (method 10): ( ___ , ___ ); n pairs ___.
Same shell for T1b-T2 (high, 30 pairs) and T1b-T3 (sensitivity, refused/cap cells as not accepted).

T1b-T4. Per line

| Line | Effort | Seed | Iter | Cells | ok | loop_limit | other failed | refused (excl.) | billing reruns | Requests | Repairs | Tool calls | Billed USD | Booked USD |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| L1 | medium | 4 | 6 | | | | | | | | | | | |
| L2 | medium | 4 | 12 | | | | | | | | | | | |
| L3 | medium | 5 | 12 | | | | | | | | | | | |
| L4 | medium | 5 | 6 | | | | | | | | | | | |
| L5 | high | 4 | 6 | | | | | | | | | | | |
| L6 | high | 4 | 12 | | | | | | | | | | | |

T1b-T5. Decision rules (medium)

| Rule | Threshold | Value | Holds? |
|---|---|---|---|
| (a) loop_limit @12 | <= 3 of 60 (floor 5% if fewer) | | |
| (b) estimate, lower bound | >= 0, > -0.05 | | |
| (c) USD/accepted 12 / 6 | <= 1.25 | | |
| Verdict | | | |
| High replicate estimate < 0? | | | |

T1b-T6. Failure codes by limit and effort (code x {@6, @12} x {medium, high}), counts.

**Process fields to report.** Line start/end times (EST); rc per line; wrapper mw5.2 fa944a6c and driver t1brun.sh
0bbd9eb2 (§23); binary re-hash 46/46 per line; dry-run W and cap C per line; S before each line; study spend vs 120.00;
key switches and keys used; billing reruns; 1.00 watcher log and 6.00 alarms with GO file times; credit gate lines;
MIDI batches between lines; the L1 aggregate disclosure (T1b-3).

**Input files (paths/patterns only).** MidiGenesis-out `midi/T1b/L1..L6/cells.jsonl`, `.../result.json`,
`.../checkpoint*`, `midi/T1b/songs/index.csv` (+ sha256); the T1b run log written by t1brun.sh and `t1b-state.txt`;
the per-line wire logs; spend-total reads before/after each line; `T1b-GO-L<n>` files. Fields read: arm, prompt, seed,
status, error, repairs, requests, tool_calls, usd (usd only cross-checked; billed USD from the wire log, G5).

**Checks before reading outcomes.**
1. Six line folders present, or the cut documented; each line's cells.jsonl sha256 recorded.
2. Cell counts: 30 distinct (prompt, seed) per line after G2 dedupe; duplicates listed with attempt number.
3. Every cell's line key (iterations:seed:effort) matches its folder (mw5.2 enforcement).
4. Spend: engineering share delta per line = wire-log charged sum (difference 0.000000, §20.2 method); study total
   <= 120.00; booked-not-billed amounts listed.
5. Binary re-hash logs 46/46 for every line.
6. Method-10 golden check passed (G1) and script sha256 logged.

---

## Part 2. T2: role tokens {400, 1500} x role turns {4, 8} (reserve build 8555d5e46)

**Registered (midi-lane-studies-protocol.md §3, A4-A8).**
- Primary outcome: role-loop failure rate per song = role loops ending in `response.tool_input`,
  `response.truncated` or `tool.loop_limit`, divided by role loops in that song. A4 widens failure: a loop also fails
  when its request is refused unsent for `budget.tokens`, or its granted output cap is below the cell's role cap
  because the session total ran low.
- Estimands over complete blocks: tokens effect = mean over blocks of [mean(f(400,4), f(400,8)) - mean(f(1500,4),
  f(1500,8))]; turns effect on loop_limit hits per song = mean over blocks of [mean(h(.,4)) - mean(h(.,8))]; turns
  effect on approved proposals per song (8 minus 4). 90% percentile bootstrap over blocks, 10,000 resamples, seed
  20261209.
- Decision rules. Tokens positive: mean failure rate at 1500 <= 0.30, tokens effect lower bound > 0, completed songs
  at 1500 >= at 400 minus 1 per 24, mean USD per song at 1500 <= 2 x at 400. Turns positive: both turns intervals
  exclude 0 in the favourable direction.
- Secondary: approved proposals per song, song completion, plan validity, offline diagnostics as guards, USD and wall
  time per song; `budget.tokens` refusals and reduced caps per cell (A4); session total 32768 in every cell (A4-b/A5).
- (400, 4) is the study baseline, not the product default (A5).

**Unit and pairing.** Block = (brief, seed), 12 briefs x seeds 1, 2 = 24 blocks, 4 cells each (96 rows,
t2-order.txt 7438a6cc). Only complete blocks enter the estimands (T2-2).

**Method.** Block-level contrasts as above; bootstrap per T2-6. f per song per T2-1; h = count of `tool.loop_limit`
loops per song; approvals per field map (T2-4).

**Classification.**

| Event | Class | Basis |
|---|---|---|
| loop ends `response.tool_input` / `response.truncated` / `tool.loop_limit` | failed loop | §3 |
| loop refused unsent `budget.tokens`, or granted cap < role cap | failed loop | A4 |
| rows 3-24 attempt 1 (credit 400, 0 tokens) | operational; attempt 2 is the row | §31(b), §31 update, §32 |
| any later 0-token billing 400, rerun | last attempt that reached the model | §32 upd. 2, G2 |
| song stopped by cap, reserve 100.00 or 22:30 stop | row missing; block incomplete, listed | §3, A6 |
| rc 3 plan refused (0 role loops) | analysable song, f undefined | T2-1 (proposed) |
| route failure after tokens | analysable song, loops as recorded | T2-3 (proposed) |
| rc 3 lock conflict (A8 "logs rc 3 and continues") | check cause; if no send, row missing | A8, needs lead's cause |
| song > 6.00 USD | counts; driver pauses | A8 |

**Table shells.**

T2-T1. Per cell (complete blocks / all rows)

| Cell (tokens, turns) | Rows planned | Analysable | Complete blocks | Songs committed | Plan refused | Role loops | Failed loops | of which tool_input / truncated / loop_limit / budget.tokens / reduced cap | Mean f | Mean h | Mean approvals | Billed USD mean (max) | Booked USD | Wall time mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| (400, 4) | 24 | | | | | | | | | | | | | |
| (400, 8) | 24 | | | | | | | | | | | | | |
| (1500, 4) | 24 | | | | | | | | | | | | | |
| (1500, 8) | 24 | | | | | | | | | | | | | |

T2-T2. Estimands

| Estimand | n blocks | Estimate | 90% bootstrap ( lo , hi ) | Favourable direction |
|---|---|---|---|---|
| Tokens effect on f (400 minus 1500) | | | | > 0 |
| Turns effect on h (4 minus 8) | | | | > 0 |
| Turns effect on approvals (8 minus 4) | | | | > 0 |

T2-T3. Decision rules

| Rule | Threshold | Value | Holds? |
|---|---|---|---|
| Mean f at 1500 | <= 0.30 | | |
| Tokens effect lower bound | > 0 | | |
| Completed songs 1500 vs 400 | >= 400 - floor(2n/24) | | |
| Mean USD/song 1500 / 400 | <= 2 | | |
| Tokens positive | | | |
| Turns: h interval excludes 0 (fav.) | | | |
| Turns: approvals interval excludes 0 (fav.) | | | |
| Turns positive; k* | | | |

T2-T4. Incomplete blocks and missing rows (block, row, cell, reason, attempts).

T2-T5. Per block log (block, stream position, preceding MIDI batch, rows start/end, key used).

**Process fields to report.** Driver shas in use (068667a9 pinned; d4c04da9 and 611ed183 actually ran, §30/§32);
wrapper mwt2.sh 759b4d30; binary 44d35cd1 re-hash; deviation item 43; session_output_tokens = 32768 in every
result.json; the 10:40 false stop (0 songs sent); the 22 billing refusals rerun (rows 3-24), key-2 capped 192.42; keys
used per row; reserve S before each row, dry-run W, C; booked vs billed (§31(c), 4.20 USD booked not billed); 6.00
alarms; credit gate lines; time stops; k* for §4 and listening.

**Input files (paths/patterns only).** MidiGenesis-out `<T2>/<brief>_s<s>_t<t>_k<k>[<SUF>]/result.json` (and checkpoint,
wire log); `<T2>/songs/index.csv`; `T2-run.log`; `t2-state.txt` (+ `.bak-row24`); repo
`docs/lab/research-review-audit/t2-order.txt` (7438a6cc); `midi/briefs/t2-briefs-12.txt` (ac89bd40); reserve
spend-total reads; ks.sh logs.

**Checks before reading outcomes.**
1. t2-order.txt and t2-briefs-12.txt hashes match A3/A7.
2. For each of 96 rows: the analysable attempt folder exists, its configuration (brief id, seed, t, k, 32768, effort
   high, duration 180) matches its row; attempt-1 folders of rows 3-24 present and 0 tokens.
3. Count complete blocks; list incomplete ones (A6: at most one at a cut).
4. Field map accepted (T2-4) before opening any result.json beyond the configuration fields.
5. Spend: reserve delta = wire-log charged sum plus listed booked-not-billed; total <= 100.00.
6. Bootstrap script sha256 logged; a planted run on synthetic blocks reproduces known intervals.

---

## Part 3. RR: post-RC1 replication supplement (research share, cap 150.00)

**Registered (rr-replication-protocol.md §4, C2).**
- RR-1: pair = (prompt, seed), seeds 31, 32 (C2); accepted = `status == "ok"`; tools minus direct; 90% paired
  Newcombe interval (method 10). Replication criterion: 90% lower bound > 0 -> "T1 replicated", else "not
  replicated". Estimate reported beside T1's (+0.317, 0.208 to 0.420). Pooled T1 + RR-1 (seeds 2, 3, 31, 32; 120
  pairs) descriptive only. Also loop_limit count, cost per accepted plan, failure codes. Direct cells also count as A
  samples 6-7.
- Arm samples A-D: each new plan realised offline at engine seeds 1-5 and scored by the registered offline route,
  after the paid lane, at 0 USD. Reported as sensitivity rows beside RC1's own: the registered variance statistic
  (per-brief range and SD, medians over briefs) with and without RR samples; RC1's arm contrasts recomputed
  descriptively. No tests, no p values, nothing joins the Holm family.

**Classification.**

| Event | Class | Basis |
|---|---|---|
| RR-1 cells | as T1b table (accepted / outcome / refused excluded / billing rerun) | T1 §2, G2-G4 |
| Arm C plan refused or failed | 0 under ITT | §20.6, §23 |
| Arm C plan exists, route failed after | plan realised offline; route failure in route-completion rate; sensitivity 0 | §20.6 |
| Bench cell, provider refused before answer | missing; sensitivity 0 | §20.6 |
| Line stopped by cap | supplement ends; later lines not run | RR §3 |
| D rank: brief with no candidate | not ranked; listed; each attempt own folder | §3, §23 |

**Table shells.**

RR-T1. RR-1 2x2 (direct rows x tools columns, as T1). Difference ___; 90% interval ( ___ , ___ ); n ___; verdict ___.

RR-T2. Beside T1

| | Pairs | Tools ok | Direct ok | Difference | 90% interval | Note |
|---|---|---|---|---|---|---|
| T1 (seeds 2, 3) | 60 | 54 | 35 | +0.317 | (0.208, 0.420) | frozen; recheck per G1 |
| RR-1 (seeds 31, 32) | | | | | | verdict row |
| Pooled (descriptive) | | | | | | no verdict |

RR-T3. RR-1 per arm: cells, accepted, billed USD, USD per accepted, requests, repairs, tool calls, loop_limit,
failure codes.

RR-T4. Per arm sample counts: arm, sample no., line, plans usable, ITT 0, route failures, missing.

RR-T5. Variance statistic per arm: RC1 only vs RC1 + RR (median per-brief range, median per-brief SD).

RR-T6. RC1 arm contrasts recomputed with all samples, descriptive, beside RC1's own values.

**Process fields to report.** Per line: start/end, rc, S, W, C, supplement spend vs 150.00, key switches, billing
reruns, re-hash 46/46, wrapper rvr.sh 52e6ed34 and driver rr.sh 15ac1331 (§22.1), deviation item 45, time stops,
6.00 alarms and GOs, MIDI/T1b/T2 lines between RR lines.

**Input files.** MidiGenesis-out `OS/RR-1..RR-5/` (cells.jsonl, result.json, per-brief aisong folders for RR-3/RR-5),
kept `mgl/` plans, `songs/index.csv`, the RR-4 rank folders (one per attempt), rr.sh logs and wire logs, research
share spend-total reads. RC1 registered arm outputs only after T6 and only through the registered offline route.

**Checks before reading outcomes.**
1. Seeds 31, 32 on RR-1 and RR-2 and 21-30 on RR-4 in every cell; P001-P030 only.
2. Counts per line: RR-1 120 cells, RR-2 60, RR-3/RR-5 30 briefs each, RR-4 300 cells (after G2 dedupe).
3. Spend: research share delta = wire sum; total <= 150.00.
4. Method-10 golden check done (G1) before the RR-1 interval.
5. The arm-sample analysis waits until RC1's registered analysis (T6) exists; RR rows never replace RC1 rows.

---

## Part 4. Protocol O: F vs O (primary) and O vs O-min (pilot)

**Registered (§5, O1-O6).**
- Primary: paired completion over the 40 brief-seed pairs (20 m-batch-briefs-v1 briefs x seed labels 4, 5);
  complete = aisong rc 0 with a committed song; O minus F; 90% paired Newcombe interval (method 10, as published;
  research checks against published rows first); reported with the four cell counts.
- Secondary (descriptive): plan-refusal rate per arm; provider max-tokens rate per arm (O1); repairs used per O song;
  guards: validator pass, form within the brief, lock violations, loop-limit and truncated counts, USD per song mean
  and max, wall time. No guard picks a winner; no metric is called quality.
- O3 (exploratory, descriptive): metric profile as paired differences over complete pairs with the count of metrics
  looked at; process per O song (repairs and what each repaired, tool turns, plan tokens vs 8192, cost, time); for
  each F failure that O completed, which setting the record shows was used.
- O4: owner-only listening, 20 complete F/O pairs, counts only, no sign test, never pooled.
- O5/O6 pilot: O vs O-min paired completion, 90% paired Newcombe interval, labelled "exploratory tool-turn pilot" (T2
  variant) or "exploratory tools-off pilot" (T0 variant) "on development briefs; not RC1, not confirmatory". No
  pooling with F vs O.

**Unit and pairing.** Pair = (brief, seed label). F = M3 as recorded; O and O-min = same brief text and seed label on
v2. Three arms, two separate 2x2 tables (F vs O, O vs O-min); never a three-way test.

**Classification.**

| Event | F | O / O-min | Basis |
|---|---|---|---|
| rc 0, committed, .mid indexed | complete | complete | §5, O-d |
| rc 3 plan refused | not complete (ITT) | not complete | O1 |
| rc 3 provider max-tokens stop | not complete (ITT) | not complete | O1 |
| transport failure after tokens | not complete; sensitivity excl. | same | O-b (proposed) |
| 0-token billing 400 | operational: pair excluded, sens. F not complete | rerun, attempt 2 counts | §32, §33, O-c |
| key-5 dry / yield to registered lines | n/a | missing, reason "credit: yielded to registered lines" | §33 |
| 300.00 cap stop | n/a | missing; complete pairs analysed; O pairs before O-min | O2, O5 item 4 |
| 22:30 Sat / quiet window | n/a | missing | §5 |
| > 6.00 USD | n/a | counts; pause until O-GO file | §5 |

**Table shells.**

O-T1. F vs O (complete pairs)

| | O complete | O not complete | Total |
|---|---|---|---|
| F complete | | | |
| F not complete | | | |
| Total | | | |

O - F: ___; 90% interval (method 10) ( ___ , ___ ); n ___. Sensitivity rows: O-b exclusion; O-c billing cells.

O-T2. O vs O-min: same shell, label per O6 variant.

O-T3. Missing pairs: brief, seed, arm, reason (cap, yield, key-5, time stop, all keys refused).

O-T4. Per arm process (F, O, O-min): attempts, complete, plan refused, provider max-tokens, transport failures,
repairs used (mean, max), tool turns (mean, max), plan tokens (median, max, count > 8192), loop_limit, truncated,
validator pass, form within brief, lock violations, billed USD mean/max, wall time mean.

O-T5. F failures completed by O: brief, seed, F failure code, O setting the record shows used (plan tokens > 8192,
repair n, turns > 4).

O-T6. Metric profile (after O ends): metric id, n pairs, median paired difference O - F; header states number of
metrics looked at.

O-T7. Order position (O-min pilot): completion by first vs second within pair.

O-T8. Listening (O4): pairs played, O preferred, F preferred, none, part B usable / weak / garbage per lane.

**Process fields to report.** v2 commit and binary sha256, bin-manifest, defaults-identity record (GO 1); ledger test
(GO 2); O wrapper and driver shas and no-send tests (GO 3); deviation entry and protocol sha after O2 (GO 4); first
dry-run W (GO 5); O6 variant line; S0 and spend vs 300.00; key-5 use and any yield; credit gate lines over both rings;
O-GO alarm files; the lane running beside each O song at start and end (§4).

**Input files.** F: MidiGenesis-out `midi/M3/` per-song result.json and index, `midi/M3-run.log` (per-brief lines,
not the END line, O1). O and O-min: the O folder named by the driver (`midi/O*/<brief>_s<seed>[...]/result.json`,
`songs/index.csv`), the O run log, the order file, O-GO files; `midi/briefs/m-batch-briefs-v1.txt` (76e4d18c).
Listening: the seeded draw files and the answer key outside the listening folder.

**Checks before reading outcomes.**
1. GO 1-5 recorded; O6 variant line exists (O-a).
2. Every O and O-min command equals M3's logged command for that row plus only the preset options (and
   `--role-tool-turns 2` or `--role-tools off` for O-min).
3. Pair counts: 40 F rows from M3-run.log per-brief lines; O and O-min rows present or with a missing reason.
4. F billing-refusal scan done (O-c), process fields only.
5. Spend: share delta = wire sum; total <= S0 + 300.00; O-min before production.
6. Brief-form table written (O-g) and listening seeds named (O-h) before any song is opened or rendered.
7. Method-10 golden check (G1).
