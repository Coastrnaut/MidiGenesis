# RR: post-RC1 replication supplement (exploratory), research draft 2026-12-10

**Status:** DRAFT. Nothing in it has run.

**Basis:** the owner asked, in this research session (2026-12-10), "is there any way to use the unused research money for more experimental data to generate a better eveidence and a stronger argument". Research recommended two kinds of run, about 150-200 USD of the 279.491272 research room:

- repeats of the strongest existing result on fresh samples;
- balanced extra samples for every arm.

The owner answered in this research session: "yea draft the repeat studies as recomennded".

**Before the first send, three things must exist:**

- the owner's words approving the run and a cap, relayed verbatim;
- this file frozen at a named commit with its sha256;
- the lead's deviation entry with the owner's words. That entry reverses T4's release of this money to the MIDI lane.

**Label:** "post-RC1 replication supplement, exploratory; not an RC1 entry, not pooled into any registered analysis".

## 1. Why these runs

- **More briefs would help most, but none can be used.** All 30 tuning briefs are in use, and the holdout and the 400 USD study's briefs must stay unexposed (rc1-supplement-spend-plan.md 2.1). So the only levers are:
  - (i) repeating a result on new samples;
  - (ii) more samples per brief, which lowers within-brief noise in every arm comparison.
- **Outcome-blind choice for the arm samples.** The arm samples (RR-2..RR-5) follow one balance rule, chosen without reading any RC1 contrast. Research has not computed or read any stage-2 or RC1 arm contrast (T6 is pending). The rule: every arm gets the same addition, two more LLM samples per brief for A, B and C, and one more k = 10 draw for D.
- **RR-1 is a deliberate replication of a seen result.** It repeats T1 (tools at 6 iterations vs direct: +0.317, 90% interval 0.208 to 0.420, t1-report.md) on new seed labels, and its report says so.

## 2. Route and shared rules

- **Binary:** the frozen 3190b5597 bin-root (manifest cddd8b152), re-hashed 46/46 before each line.
- **Model and share:** model claude-opus-5-5, `--share research`, `--timeout 600`, `--repo W`.
- **Briefs:** only P001-P030 of tuning.json.
- **Per line:** a fresh `--checkpoint`, `--keep-copy OS/songs`, its own `--out`, and `--work` for aisong. Nothing is resent.
- **Seed labels.** The request text carries no seed, so seeds are labels only. RR lines use labels that no earlier A/B/C/D line used, which the lead confirms from the run records before the first send:
  - bench: 6 and 7;
  - D: 21-30;
  - aisong: `--seed 1` with a fresh checkpoint, as C2 and C3 were run.
- **End check per line:** the R-block end check (rc1-supplement-block-checks.md K01-K15 as applicable), with:
  - the rc 3 rule of 1386e257b;
  - the automatic key-switch rule;
  - one paid run at a time, with MIDI, T1b and T2 between lines only, never inside one;
  - the 6.00 USD per-cell or per-brief tail alarm, which pauses the supplement after its line until research's GO.

## 3. Lines, in this order

| Line | What | Command core (plus section 2) | Planning cost |
|---|---|---|---|
| RR-1 | T1 replication; also A samples 6-7 | `bench --effort medium --arms claude-direct-mgl,claude-tools --prompts 30 --seeds 6,7 --repairs 1 --tool-iterations 6 --a4 no` | 28 (T1 measured 27.88) |
| RR-2 | B samples 6-7 at the registered B setting | `bench --effort medium --arms claude-tools --prompts 30 --seeds 6,7 --repairs 1 --tool-iterations 2 --a4 no` | 8 |
| RR-3 | C sample 4 | `aisong --effort medium --brief-id P0nn --hints yes --seed 1`, P001-P030, one process per brief | 17 (C3 measured 16.87) |
| RR-4 | D draw 3 (k = 10), then the offline rank as in R-5 D1 | `bench --effort medium --arms claude-direct-mgl --prompts 30 --seeds 21,...,30 --repairs 0 --a4 no` | 21 (D2 measured 20.20) |
| RR-5 | C sample 5 | as RR-3 | 17 |

- **Planning total:** about 91 USD at measured costs.
- **Proposed cap:** 150.00 USD, about 1.6x that, from the research share.
- **Per line:** C = S + min(W, 150.00 - supplement spend so far). A line stopped by its cap ends the supplement.
- **RR-3 and RR-5** use the S1 per-brief room rule of R-3/R-6.
- **No line starts after Sat 2026-12-12 22:30 EST.**
- **Cut priority:** the order above.

## 4. Analysis (frozen now; descriptive except RR-1's replication criterion)

- **RR-1, T1 replication.** Pair = (prompt, seed). Same estimand, method and fields as T1: accepted = `status == "ok"`, tools minus direct, 90% paired Newcombe interval (method 10).
  - **Replication criterion:** the 90% lower bound is > 0. Then the result is "T1 replicated". Otherwise it is "not replicated".
  - The estimate is reported beside T1's. A pooled T1 + RR-1 estimate (seeds 2, 3, 6, 7; 120 pairs) is reported as descriptive only.
  - Also reported: loop_limit count, cost per accepted plan, and failure codes.
  - The direct-arm cells of RR-1 also count as A samples 6-7 for the arm analysis below.
- **Arm samples (A, B, C, D).** Each new plan is realised offline at engine seeds 1-5 and scored by the same offline route as the registered arms, at 0 USD and after the paid lane. Reported per arm, as sensitivity rows beside RC1's own and never replacing them:
  - the registered variance statistic (per-brief range and SD, medians over briefs), with and without the RR samples;
  - RC1's arm contrasts recomputed descriptively with all samples.

  There are no tests, no p values, and nothing joins the registered Holm family.
- **Disclosure:**
  - the dates;
  - that the samples were added after the registered study and after T4 released the money;
  - that the arm additions were balanced and outcome-blind, and RR-1 was a deliberate replication of a seen result;
  - drift over time confounded with sample number;
  - the one-model, one-effort, one-brief-set scope.

## 5. Interaction with other lanes

- **No evidence lines reopened.** RR lines are not RC1 entries. They do not reopen the evidence lane or change research's verdict for deviation item 41 (Round 8 merge), and they are not quiet-window entries.
- **One paid lane.** They share the paid lane with the MIDI lane, T1b and T2, between lines only.
- **Money.** The research share's MIDI room falls by whatever RR spends. With a 150 cap, at least 129.49 USD stays released to the MIDI lane.

## 6. Owner approval and freeze

- **Owner's words** (this research session, 2026-12-10 13:46 EST): "Yes, cap 150", in answer to "Do you approve running the repeat studies with a 150 USD cap from the leftover research money?"
- **Cap:** 150.00 USD from the research share. This text is frozen from this commit. Later changes come only by dated amendments below, never because of a result.
- **Still before the first send:**
  - the lead's wrapper and driver for exactly the five lines, with sha256 and no-send refusal tests, reviewed by research;
  - the lead's confirmation that seed labels 6, 7 and 21-30 are unused by earlier A/B/C/D lines;
  - the lead's deviation entry with the owner's words, reversing T4's release for up to 150.00 USD.

## 7. Amendments

**C1 (2026-12-10 08:50 EST, research): time correction and the PM-session approval.**

- **Time correction.** Section 6 gives the owner's "Yes, cap 150" at "13:46 EST". That time was UTC: the shell's America/New_York lookup fell back to GMT. The correct time is **08:46 EST**.
- **Second approval, same decision.** The owner also approved in the PM session (relayed verbatim by the PM, Thu 2026-12-10 EST): "Run, cap $150 (Recommended)". The options offered were cap 150, cap 100 or don't run.
- **Unchanged:** the cap (150.00) and the rest of the protocol.

**C2 (2026-12-10 09:00 EST, research, before any RR send): seed labels for RR-1 and RR-2.**

- **The collision.** The lead's check of the run records (operator-binary.log, room.log, cells.jsonl) shows claude-direct-mgl seed labels 1-10 used by RP-031 stage 2's D draws and 11-20 by R-5 D2. RR-1's direct arm at 6 and 7 would repeat labels. claude-tools used 1-4. Labels 21-30 are unused.
- **The fix:** RR-1 and RR-2 use **`--seeds 31,32`** for both arms. RR-4 keeps 21-30. RR-3 and RR-5 keep aisong `--seed 1` with fresh checkpoints.
- **Why both lines move.** The bench compiles each plan at its cell seed (real_validation.cpp:3783-3785 at 3190b5597). Distinct labels therefore also keep realisations distinct from earlier lines. RR-1 and RR-2 stay aligned on the same labels.
- **Section 3 and section 4 read with 31,32 in place of 6,7.** The pooled T1 + RR-1 estimate covers seeds 2, 3, 31 and 32. The arm samples are counted by sample number, not by label.
