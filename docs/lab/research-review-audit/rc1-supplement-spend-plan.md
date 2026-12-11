# RC1 supplement spend plan, about 370 USD (research draft, 2026-12-09)

Status: DRAFT for the owner via the PM. Nothing in it has run. It registers nothing until the owner picks an option
and the chosen protocol text is committed with its sha256, before its first call.

Owner direction, verbatim via the PM: "do all the offline runs except the 2 wuiet ones, in tandem with the midi runs,
think fo ways to suplement the midi runs and experiments to spend the full 1000".

## 0. Rules this plan follows

- **Outcome-blind.** Every block below is chosen from protocol and cost facts only. No stage-2 value, no RC1 contrast,
  no adherence value, no song and no rank was read to write it. Sources read: `rp031-protocol.md` (frozen),
  `rp031-stage1-commands.md`, `paid-supplement-draft.md` (frozen), `study400-funding-triggers.md`,
  `rev14-candidate-studies.md` (planning prices), `option3-400-redteam.md` (RC1 per-cell figures), and the share
  constants in `tests/tools/real_validation.h`/`.cpp`. Run outputs, MidiGenesis-out and the holdout were not opened.
- **Committed first.** Each block's protocol (this file's section 3 text, as approved) is committed and its sha256 is
  written in a dated deviation-log row before the block's first call. After that it changes only by a new dated row,
  and never because of a result.
- **Exploratory.** Every block is reported as an exploratory RC1 supplement. No p values, no tests. Nothing joins the
  registered Holm family (C vs A, B, D; m = 3). Nothing moves a claim grade.
- **Briefs.** Only P001-P030 of `docs/lab/engineering/protocol/prompts/tuning.json`. Never `holdout.json`, the sealed
  holdout or its backup, and never any brief written for the 400 USD study (its dev and withheld sets must stay
  unexposed).
- **Route.** The frozen `RV` (mg_qt_tests real_validation at 3190b5597, sha256 379ee276...), `--repo W`, model
  `claude-opus-5-5` pinned, check C2 on every line, `--share research`, `--timeout 600`, fresh checkpoint per block,
  `--keep-copy`, nothing resent. The preflight uses `bench`/`aisong --dry-run yes` only. `real_validation fullsong
  --dry-run` is never used as a probe.

## 1. Money facts (from committed docs and code, not from results)

- **Shares on the frozen build** (real_validation.h:21-23, real_validation.cpp:35-41): combined cap 1000; research
  500; engineering 400; reserve 100, which is "owner-only and never selectable". `--cap` is clamped to the share. Hard
  stop Sat 2026-12-12 23:59 EST.
- **So "the full 1000" cannot be reached on the frozen build.** At most 900 is selectable (research 500 + engineering
  400). Opening the 100 reserve needs a build change, which the freeze forbids. This is the reason for the owner
  question.
- **Research room.** Before stage 2: 500 - 68.556782 spent - 0.130600 reserved = 431.312618 (rp031-stage1-commands.md).
  Stage 2 was planned at 165.802800 at 2x the measured maxima. The room after stage 2 is therefore between about 265
  (if stage 2 costs its full 2x plan) and about 350 (if it costs about its 1x plan). The PM's "about 370" is the
  upper planning line. The real room is read from `RV spend-total` after stage 2 closes, and the package is cut to fit
  it by the rule in section 4.
- **Per-cell cost pins** (stage 1 measured maxima, charged USD; rp031-stage1-commands.md):

| Arm, effort medium | Largest cell | Planning (2x) |
|---|---|---|
| A, one-shot (bench claude-direct-mgl, 1 repair) | 0.164776 | 0.329552 |
| B, tools (bench claude-tools, 2 tool iterations) | 0.119724 | 0.239448 |
| C, aisong, per brief | 0.769500 | 1.539000 |
| D, k = 10 per brief | 0.820440 | 1.640880 |

- **Reservation in flight.** The guard reserves one request's worst case before each send (real_validation.cpp:413-420).
  For bench that is about 0.78 per cell (9.351000 / 12, option3-400-redteam.md). For aisong, step 0's worst case was
  46.700890 per brief at `--max-calls 32`, about 1.46 per request. Reservations count inside `--cap`.
- **No measured pin exists for effort low or high.** Planning assumes low costs at most medium, and high at most 2x
  medium at the measured maximum (so 4x the measured maximum after the 2x factor). The first 6 briefs of each effort
  block replace the assumption with a measured maximum (section 4).

## 2. Candidates

Wall times are planning estimates, not measurements: bench about 1 min per A or B cell, D about 10 min per brief,
aisong about 5-10 min per brief at medium and up to 2x that at high. Bench lines and aisong lines may run as two
processes at once (the guard locks across processes), in tandem with the MIDI lane.

### 2.1 More briefs on all arms

- **Question.** Does a larger brief sample change the picture on all arms?
- **n, cost.** No admissible briefs exist. tuning.json has 30 and all 30 are used. The holdout is protected. The 400
  study's briefs must stay unexposed. Writing new briefs with attribute verdicts takes days and has no review path
  before Dec 12.
- **Recommendation: don't.** Reason: no brief source that is both admissible and ready.

### 2.2 More samples per brief on every arm (balanced repeats)

- **Question.** How large is LLM sampling variance per arm, on all arms, by one pre-stated balance rule? Today A has 4
  samples per brief, C has 2, B has 1 and D has 1 draw of 10 plans. The rule, stated before any result: every
  single-plan arm reaches at least 3 samples per brief when its planning cost is at most 0.35 per cell, or 3 samples
  for C (B2-B4 bring B to 4 like A; C3 brings C to 3); D gets one retest draw (D2).
- **n, cost (planning 2x).** B2-B4: 90 cells, 21.55. C3: 30 briefs, 46.17. D2: 30 briefs x 10 plans, 49.23.
  Total 116.95. In flight: about 0.78 (bench) or 1.46 (aisong) per request.
- **Wall time.** B2-B4 about 1.5-3 h; C3 about 2.5-5 h; D2 about 5 h.
- **Dependencies.** Stage 2 closed and `spend-total` recorded. D2 uses the same offline ranker
  (`studio lab rank --ranker composite`, never seeing attribute verdicts).
- **Protocol needs.** Fresh checkpoints so nothing is replayed. Seed labels only (the request text carries no seed):
  B `--seeds 2,3,4`; D2 `--seeds 11,...,20`; C3 `aisong --seed 1` with a fresh checkpoint, as C2 was run. Realisation
  at engine seeds 1-5 as registered. Report per-brief range and SD per arm and their medians over briefs, the same
  statistic as the registered variance block. No ICC, no test.
- **Disclosure.** "Exploratory RC1 supplement: extra LLM samples per brief on arms B, C and D, chosen by a fixed
  balance rule before any RC1 outcome was computed. Descriptive only."
- **Recommendation: do.** Reason: answers a variance question for every arm, not only the arms that look good; cheap
  per dollar; also gives the 400 study's T3 one RC1 sensitivity row per arm (section 2.7).

### 2.3 Effort ablation (low, medium, high) on arm C, and on arm A

- **Question.** How do cost, validity and adherence of the product route change with the effort setting? Medium was a
  registration choice (paid-supplement-draft.md §8: the product default), not a measured optimum. Arm A, at a few
  dollars, shows whether any effect is route-specific.
- **n, cost (planning).** C-low 30 briefs, 46.17 (at medium's 2x). C-high 30 briefs, 92.34 (at 2x medium's 2x).
  A-low 30 cells, 9.89. A-high 30 cells, 19.77. Total 168.17. Medium is already in RC1 (C1, C2; A samples 1-4).
- **Wall time.** C-low about 2.5-5 h; C-high about 5-10 h; A blocks about 1 h together.
- **Dependencies.** `--effort low|medium|high` is accepted on the frozen route (usage text at real_validation.cpp:2232);
  the per-block dry run confirms it on aisong before any call.
- **Protocol needs.** Same briefs, seed 1, fresh checkpoints. Order within brief alternates (odd briefs low then high,
  even briefs high then low) so drift does not line up with effort. Effort xhigh and max are out (cost unknown).
  Compare medium with the RC1 medium cells descriptively (medians and ranges per effort).
- **Disclosure.** "Exploratory effort ablation of the registered route parameter (medium); low and high run after the
  registered study on the same 30 tuning briefs; medium cells come from RC1. Descriptive only; run later in time than
  medium, so drift is confounded with effort."
- **Recommendation: do.** Reason: an open design parameter of the shipped route, pre-stated, applied to all briefs.
  C-high is the largest cost risk, so it is metered by the 6-brief rule in section 4.

### 2.4 Arm B at a higher setting

- **Question.** Does arm B behave differently with a looser tool bound?
- **Facts.** The registered B is n = 30 at `--tool-iterations 2` and is already at n = 30. No higher B n is registered.
  The registered pre-analysis rulings say any change to arm B is an owner decision, and the stage 1 commands record
  B's 6/6 `tool.loop_limit`.
- **Recommendation: don't** (as a supplement). Reason: the only motive for a looser bound is that observed failure,
  so the choice is not outcome-blind. More B samples at the registered setting are in 2.2. If the owner wants a
  loosened B, it is a Round 8 design item, not an RC1 supplement.

### 2.5 The 30 tuning prompts and arm D (earlier evidence cap)

- **Facts.** Both are already registered and in RC1: stage 2 runs P001-P030 on A, B, C and D (k = 10).
- **Recommendation: don't** (nothing left to buy). D's retest draw is D2 in 2.2.

### 2.6 Realisation variance (repeat cells)

- **Question.** How much of a cell's value comes from the engine seed, not the plan?
- **Cost.** 0 USD: realisation is offline. More engine seeds (for example 6-10) add no paid call. Repeat paid cells are
  the LLM-variance blocks of 2.2.
- **Recommendation: maybe (0 USD).** Run engine seeds 6-10 offline as a separate sensitivity row, fixed now, only if
  the offline lane has time after the registered realisation. It never replaces the registered seeds 1-5.

### 2.7 Test-retest pairs (also a T3 sensitivity row for the 400 study)

- **Question.** Within-arm agreement of two samples on the same brief.
- **Facts.** T3 is defined on S1/S2 of the post-X06 scoped route, which the frozen build does not have. RC1 can only
  give the "one within-arm test-retest summary per arm" allowed in study400-funding-triggers.md §6, beside T3, never
  changing it, and with no per-brief values passed to the 400 decision.
- **n, cost.** Covered by 2.2 (B2, C3, D2 give each arm a retest pair). No extra block.
- **Recommendation: do, inside 2.2.** Reason: no extra money, and the field rules already exist.

### 2.8 Album or long-form sets for evidence and the MIDI lane

- **Question.** Does the route hold up over multi-song or long-form work?
- **Facts.** The evidence route's registered commands are single-brief `bench` and `aisong`. The album campaign path
  (real_validation.cpp:3228-3304, album bible stage) is the MIDI lane's route. Album briefs would need new multi-song
  briefs with no attribute verdicts, so no registered outcome exists.
- **Recommendation: don't, from the research share.** Reason: no outcome rule and no ready briefs. Album and
  long-form sets belong to the MIDI lane under the engineering share (400). If engineering runs them, research can
  list their cost and failure counts descriptively, as context only.

## 3. Ranked package (research share, planning at 2x)

| Rank | Block | Lines | n | Planned USD | Cumulative |
|---|---|---|---|---|---|
| 1 | B2-B4, extra B samples | `bench --arms claude-tools --prompts 30 --seeds 2,3,4 --repairs 1 --tool-iterations 2 --a4 no --effort medium` | 90 cells | 21.55 | 21.55 |
| 2 | A effort low and high | `bench --arms claude-direct-mgl --prompts 30 --seeds 1 --repairs 1 --a4 no --effort low`, then `--effort high` | 60 cells | 29.66 | 51.21 |
| 3 | C3, third C sample | `aisong --effort medium --seed 1 --brief-id P0nn --hints yes`, fresh checkpoint | 30 briefs | 46.17 | 97.38 |
| 4 | C effort low and high | `aisong --effort low` and `--effort high`, alternating order by brief | 60 briefs | 138.51 | 235.89 |
| 5 | D2, second k = 10 draw | `bench --arms claude-direct-mgl --prompts 30 --seeds 11,...,20 --repairs 0 --a4 no --effort medium`, then offline rank | 300 plans | 49.23 | 285.12 |
| 6 | C4 tail, fourth C sample on P001-P015 | as rank 3 | 15 briefs | 23.09 | 308.20 |
| - | Reserve (price overrun on started blocks only) | - | - | 50.00 | **358.20** |
| - | 0 USD: engine seeds 6-10 offline (2.6, maybe) | offline | - | 0 | - |

Every paid line also carries `--provider claude --model claude-opus-5-5 --share research --cap CAPS --timeout 600
--repo W --checkpoint <fresh> --keep-copy <out>/songs --out <out>/<block>`, and aisong lines carry `--work`. Outputs
go to MidiGenesis-out under `rc1-supp/<block>`, with index.csv and sha256 re-check, as in the supplement's §9.
This repository keeps only paths and hashes.

Expected spend at the measured 1x maxima is about half the planned figure (about 155), and lower at typical cells.
Rank order is the cut order: if the room is short, the lowest ranks are not run.

## 4. Cap-stop rule

1. **Start value.** After stage 2 closes and before any supplement call: S0 = research share spent + reserved from
   `RV spend-total`. Room R0 = min(370.00, 499.00 - S0). Recorded in the run notes.
2. **Fit, before any call.** Blocks run in rank order. The included blocks are the longest prefix of section 3 whose
   cumulative planned cost plus the 50 reserve fits R0. A block that only partly fits is cut to the largest n in the
   fixed brief order (P001 upward). Recorded before the first call. If R0 is below 71.55 (rank 1 plus reserve), the
   reserve shrinks to 10.00 first.
3. **One cap on every line.** `--cap CAPS` with CAPS = S0 + R0, at most 499.00. The route refuses any request whose
   worst case passes it, before sending. A refused cell is "not run (cap)", never resent.
4. **Effort blocks are metered.** After the first 6 briefs of C-low and of C-high (and the first 6 cells of A-high),
   the rest of that block is cut to the largest n whose cost at 2x the measured maximum fits the block's allocation.
   The reserve pays only for overrun on cells already started, never for more n.
5. **Per-brief room for aisong.** Before each brief, with nothing in flight: CAPS - spent - reserved must be at least
   2x the largest cost measured so far in that block (5.00 before the first medium or low brief, 10.00 before the first
   high brief). Otherwise the block stops and the rest is "not started (room)".
6. **Time stops.** No new bench line after Sat Dec 12 22:00 EST, no new aisong brief after 22:30 EST. The route's
   own hard stop is 23:59 EST.
7. **Stops.** Any rc other than 0 (with the registered aisong plan-refusal exception), any replay refusal, any
   provenance mismatch or any hash mismatch stops that line and is reported. Nothing is resent. No silent switch of
   model, provider or route.
8. **Quiet windows.** No supplement line runs inside the quiet windows for E46, E41 or E49.

## 5. Owner question

The frozen build makes the 100 USD reserve unselectable, so about 900 of the 1000 can be spent. How should the research
share's remaining room (about 265-370, read after stage 2) be used?

1. **Full ranked package (Recommended).** Ranks 1-6 plus a 50 USD reserve, about 358 planned, cut from the bottom to
   fit the real room. Balanced repeats on every arm, the effort ablation on C and A, and a C4 tail. The 100 reserve
   stays unspent.
2. **Variance only.** Ranks 1, 3 and 5 (B2-B4, C3, D2) plus a 30 reserve, about 147 planned. No effort ablation. The
   rest of the research share stays unspent.
3. **Package plus long-form in the MIDI lane.** As option 1 for research, and engineering runs album or long-form sets
   under its own 400 share. Research lists their cost and failure counts descriptively as context, not evidence.

## Owner decision and protocol status (2026-12-09 evening)

Owner, verbatim via the PM session: "Full ranked package (Recommended)". Ranks 1-6 plus the 50 USD reserve, cut from
the bottom to fit research's real room R0 = min(370, 499.00 - S0), with S0 read from `spend-total` once stage 2
closes. The 100 USD reserve stays unspent. Every condition in this file applies as written. The key ring allows one
paid stream, so research lines alternate with the engineering MIDI batches M0-M5 in an order agreed with the lead
and recorded in rp031-stage1-commands.md before the first call. This file, at the commit that adds this section, is
the frozen protocol of the RC1 exploratory supplement: its sha256 is recorded in rp031-stage1-commands.md before any
call, and any later change is a dated deviation. All results are exploratory; none is confirmatory.
