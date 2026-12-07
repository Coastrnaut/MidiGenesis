# Paid evidence supplement, 500 USD: draft for the owner (research lead, 2026-12-07)

Status: DRAFT design, owner-approved in principle (decisions below); not yet registered, nothing spent. The owner's split "Evidence 500, MIDI 400" was relayed by the PM and needs the owner's own confirmation in the research session before it becomes a cap. The MIDI production work (about 400 USD) is engineering's and is not evidence.

## 1. What money can and cannot buy

- **No frozen entry has a paid arm.** All 42 Round 6 entries are offline and computational, and their texts and sample sizes are hashed in `scripts/experiments/frozen.json`. Money cannot enlarge any of them without a refreeze, and steering 3B does not allow replacing frozen hashes. The 17-primary Holm family stays as it is.
- **What money can buy** is a new study, registered before any call and before MG-769. It is reported as a preregistered supplement in its own multiplicity family. Under the frozen v2 decision rules it does not move any claim grade. The paper reports it beside the graded evidence, with p values and intervals.
- **The gap it fills.** Limitation L17: no Round 6 entry measures agent effectiveness at matched budget (C04 stays a question). The provider data in E59 are recorded only, and Claude and Qwen are never contrasted there.
- **RP-031** (40 USD, exploratory, owner 2026-12-06) becomes stage 1 of this study (section 4), not a separate run. Its mock step 0 and the no-send real-path probe still come first.

## 2. Units, arms and outcome

- **Briefs.** All 30 prompts of `docs/lab/engineering/protocol/prompts/tuning.json`. Every one has at least 3 non-null attribute verdicts in `scripts/experiments/prompt_attributes.json`.
  - Limitation: this is the development set used to tune the prompt kit, so the Claude arms may be favoured. That is stated.
  - The 30 prompts of `protocol/prompts/holdout.json` would be cleaner. Using them is an owner decision, only after MG-769, and only if no Round 6 entry relies on them being unused (to be checked before registration).
- **Model.** The newest Opus from the official model list at registration, pinned by id, with no fallback. Requested and served ids are recorded per call.
- **Arms** (route `real_validation` on the evidence build, as in `rp031-protocol.md`):

| Arm | What it is | Claude requests per cell |
|---|---|---|
| A | one-shot MGL plan, at most 1 repair | 1-2 |
| B | plan with the two read-only MGL tools, at most 1 repair | about 2-4 |
| C | product plan-first route (`aisong`: plan, approval, coordinator with role tools) | about 6-22 |
| D | matched budget: k one-shot plans, with the best chosen offline by the product's own ranker; k is fixed at registration so that D's median USD per brief is about C's (k = 10 at recorded prices) | k |
| R | offline engine-only reference A0, 0 USD | 0 |

- **Primary outcome per cell.** Brief adherence: the share of the brief's non-null attribute verdicts met on the realised notes, by the E63 rule (`prompt_attributes.json` rule and version).
  - Each plan is realised offline at 5 engine seeds (0 USD), and the cell value is the seed mean.
  - A failed or uncertain cell counts as 0 (intention to treat); per-protocol figures are shown beside it.
- **Confirmatory comparisons** (own Holm family, m = 3): C vs A, C vs B, and C vs D (matched budget). Each is a one-sided exact Wilcoxon signed-rank test on per-brief values with n = 30, with a Hodges-Lehmann shift and a bootstrap CI. All are validated R6-127 methods.
- **Descriptive only.** Cost, tokens, calls, repairs and validity per arm; Qwen strata; the variance block.

## 3. Budget (worst case at recorded prices x 2)

Recorded prices:
- MG-286: 334 requests for 13.02 USD over 30 prompts x 3 arms, about 0.15 USD per one-shot cell.
- P1a and MG-642: 0.53-1.57 USD per `aisong` song.

The newest Opus may cost more. The preflight (section 4) caps n from the route's own `worst_usd` before any call.

| Block | Cells | Estimate USD | x 2 safety |
|---|---|---|---|
| Arms A, B, C, 30 briefs, 1 Claude sample each | 90 | 61.5 (0.15 + 0.30 + 1.60 per brief) | 123 |
| Arm D, k = 10, 30 briefs | 300 requests | 45 | 90 |
| Second Claude sample of arm C (LLM sampling variance of the plan-first route) | 30 | 48 | 96 |
| Variance block: 3 extra arm A samples per brief (test-retest, Round 7 sizing) | 90 | 13.5 | 27 |
| Qwen stratum (A, B, C on loopback LM Studio) | 90 | 0 | 0 |
| **Planned** | | **168** | **336** |
| Rerun and overrun reserve (technical failures only; never to enlarge n after outcomes are seen) | | | 100 |
| **Total ceiling** | | | **436** (64 unallocated, under 500) |

## 4. Stages and stops

1. Step 0: the mock dry run on the evidence build, then the no-send real-path probe (key ring, ledger, vault, stop before dispatch).
2. Stage 1 (RP-031's 40 USD): briefs 1-6 in all Claude arms. Only cost and validity are read. Adherence is not computed until the whole study ends. The measured cost per cell then fixes the final n by the registered rule: the largest n of the fixed brief order whose worst case fits the remaining planned budget. That n is recorded before stage 2.
3. Stage 2: the remaining briefs.

- Hard stop at the evidence cap, whatever the owner confirms. Rollover is announced, an uncertain request is never resent, and nothing is switched silently.
- Runs happen Dec 10-12 on the evidence build. The hard stop is the evening of Dec 12 (owner), and the keys expire Dec 13.
- Order limitation: `bench` runs A and B in its own loop and C after, so provider drift is confounded with arm. D runs interleaved by brief.

## 5. Power at n = 30 (normal approximation to the paired test)

- MDE d ≈ 0.45 at one-sided alpha 0.05, power 0.80.
- MDE d ≈ 0.54 at the Holm first step (alpha 0.0167).
- Adherence takes at most 5 values per seed (averaged over 5 seeds), so ties reduce Wilcoxon power somewhat. The registered result states the achieved MDE.
- A null result is read as "not distinguishable at this n", never as equivalence.
- The power is fixed by the 30 briefs, not by money. The extra spend buys arms D and C2 and the variance block, not more briefs. More briefs would need the holdout prompts (section 2).

## 6. Owner decisions needed (in the research session)

1. Confirm the evidence cap of 500 USD in your own words. This replaces the 40 USD research share for this work. The C15 share constants (research 40, engineering 160, reserve 200) would need an engineering change before MG-769 to give research 500.
2. Preregistered supplement with tests (recommended) or exploratory only (no p values).
3. Briefs: the 30 tuning prompts (recommended, available now) or the 30 holdout prompts (cleaner, needs the check above).
4. Arm D (matched budget) in or out. It answers C04 and costs about 90 USD at worst case.

Registration (if approved): a dated deviation-log row with this file's final sha256 and the evidence-build commit, written before MG-769 and before any call.

## 7. Owner decisions (research session, 2026-12-07)

Answers given by the owner in the research session:
1. Evidence cap: "Confirm 500 USD". Runs Dec 10-12 on the evidence build, hard stop the evening of Dec 12.
2. Study type: "Tests, own family (Recommended)".
3. Briefs: "30 tuning prompts (Recommended)".
4. Arm D: "Include (Recommended)".

Before any call: engineering raises the research share in the C15 key ring to 500 USD before MG-769; the deviation-log registration row is written before MG-769; then step 0 and the no-send real-path probe.

## 8. Route parameters (research answers to the lead's arm check at ca2413767, 2026-12-07)

These parameters are registered with the protocol. Arms C and D depend on chores C33 and C28, so they are registered against those shas once they land.

- **Model.** `claude-opus-5-5` (the newest Opus in the route's price table), unless a newer Opus is listed and priced before registration. An unknown id is refused (`real.price_unknown`), never substituted.
- **Effort.** `--effort medium` for every Claude arm. Medium is the product route's default (aisong). Arm C stays the shipped route, and A, B and D are raised from bench's default of low to match it. The cost of that is covered by the preflight.
- **Arm A.** `bench --arms claude-direct-mgl --repairs 1 --a4 no --effort medium --model <id>`. Both overrides of the route defaults (repairs 2, a4 yes) are stated.
- **Arm B.** `bench --arms claude-tools --repairs 1 --tool-iterations 2 --a4 no --effort medium --model <id>`. The tools are the route's two read-only tools `mgl_check` and `mgl_engines` (src/evolution/comparative_benchmark.cpp:452-511). The draft's "two read-only MGL tools" means exactly these two. The request bound is 4.
- **Arm C.** `aisong` with `--effort medium`, `--seed 1` for the coordinator, the same genre and tempo hints bench sends (C33 flag), and the brief id in the kept song name. One brief per process.
- **Arm D.**
  - Generation: `bench --arms claude-direct-mgl --seeds 1..k --repairs 0 --a4 no --effort medium` in its own --out folder. The request text carries no seed, so the k plans are independent samples.
  - Selection: `studio lab rank --ranker composite` over the brief's k plans (C28 pools: each file compiled at its own seed, compile seed = the plan's seed number; a file that does not compile is reported and excluded).
  - The objectives are the product's default composite objectives. The ranker must not see the brief's attribute verdicts, because selecting on the outcome would make arm D circular.
  - Ties go to the lowest seed. If no plan compiles, the cell counts as a failure (0).
  - k is fixed at registration from the C33 dry-run worst case, so that D's median USD per brief is about arm C's (10 at recorded prices).
- **Arm R.** `studio lab arm --arm A0 --prompt <text> --seed 1`.
- **Preflight.** `--dry-run yes` (C33) gives the worst-case USD per cell and per run. Stage 1's n and the final n are set from it by the rule in section 4. Arm C's worst case, about 34 x 8192 output tokens per cell, dominates.
- **Order.** A and B share one bench loop, and C and D are separate commands. Runs go by blocks of 6 briefs in the order A+B, D, C, which reduces drift confounding without reordering within bench. The remaining confounding is stated.

## 9. Custody of paid outputs (owner decision relayed by the PM, 2026-12-07)

Owner, verbatim: "make sure all paid generated songs and midi files get saved to the C:\GIT\MidiGenesis-out repo".

- **Scope.** The no-send probe record, stage 1 and stage 2. Every arm is covered, including all k candidate plans of arm D, not only the selected one. The 0 USD Qwen stratum also goes there under its own run id. The step 0 mock run is unpaid and stays in out/ only.
- **Layout.** `C:\GIT\MidiGenesis-out\runs\<run-id>\` per run, holding:
  - every realised song as an importable .mid (each plan at each of its 5 engine seeds), plus the plan (.mgl) it came from;
  - `index.csv` with path, sha256, brief id, arm, candidate number (D), seed, model id and cost USD per cell;
  - the protocol sha256, the cost record (charged, reserved, tokens, calls) and the redacted wire log (no key material, no credentials).
- **Procedure.** Outputs are written to out/ first, and out/ keeps its copy. They are then copied, every sha256 is re-checked against index.csv, and the batch is committed and pushed to the private MidiGenesis-out repo after each stage, with no AI attribution. A hash mismatch stops the next stage until it is resolved.
- **This repository** keeps only run ids, paths and sha256 values (in `rp031-report.md` and the supplement report). No prompt or answer text is committed here.
- `holdout/` in MidiGenesis-out stays empty until MG-769 has passed and the holdout runs of record are done. This study does not touch the holdout.
