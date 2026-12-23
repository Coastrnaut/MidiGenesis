# Research: RP-242 tool grounding (Phase 0)

All counts are **unregistered and descriptive**, per folder, never pooled, read on 2026-12-12 from
`C:/GIT/MidiGenesis-out/<folder>/cells.jsonl` (field `tool_calls`, `status`, `error`) and `result.json`
(`budget.tool_iterations`, `budget.effort`). "ok" means the cell ended without an error (the plan compiled); it is a
process fact, not a quality result. Holdout folders were pruned and never opened. All lines are exploratory or RC1
records already classed by their own rulings; nothing here changes a registered verdict.

## D1. How often are offered tools called? (Claude Opus 5.5, bench, tools `mgl_check` and `mgl_engines`)

| Folder | Iterations | Effort | Tools cells | Cells with >= 1 call | Calls | Tools ok | Direct ok (same folder) |
|---|---|---|---|---|---|---|---|
| rp031/stage1/02-ab | 2 | medium | 6 | 6 | 17 | 0 (6 loop_limit) | 5/6 |
| rp031/stage2/b5-ab (b2..b5 grow 12..30, cumulative) | 2 | medium | 30 | 30 | 95 | 0 (30 loop_limit) | 13/30 |
| rc1-supp/R1-B2B4 | 2 | medium | 89 (+1 invalid request, no model) | 89 | 296 | 0 (89 loop_limit) | n/a |
| rc1-supp/RR/RR-2 | 2 | medium | 60 | 60 | 197 | 1 | n/a |
| rc1-supp/RRX/RR-6B | 2 | medium | 42 | 42 | 139 | 0 | n/a |
| midi/T1-s2 | 6 | medium | 30 | 30 | 151 | 28 | 20/30 |
| midi/T1-s3 | 6 | medium | 30 | 30 | 167 | 26 | 15/30 |
| rc1-supp/RR/RR-1a | 6 | medium | 30 | 30 | 153 | 26 | 19/30 |
| rc1-supp/RR/RR-1b | 6 | medium | 30 | 30 | 167 | 23 | 12/30 |
| rc1-supp/RRX/P3-33 (attempt-1 segment) | 6 (per protocol) | medium | 22 | 22 | 118 | 16 | 12/23 |
| rc1-supp/RRX/P3-33-e2 | 6 | medium | 30 | 30 | 156 | 23 | 14/30 |
| rc1-supp/RRX/P3-34 | 6 | medium | 30 | 30 | 167 | 26 | 18/30 |
| rc1-supp/RRX/P3-35 | 6 | medium | 30 | 30 | 172 | 23 | 16/30 |
| rc1-supp/RRX/P3-36 | 6 | medium | 30 | 30 | 156 | 28 | 11/30 |
| midi/T1b-L1 | 6 | medium | 30 | 30 | 172 | 24 | n/a |
| midi/T1b-L4 | 6 | medium | 30 | 30 | 158 | 28 | n/a |
| midi/T1b-ext/P41at6 | 6 | medium | 30 | 30 | 159 | 26 | n/a |
| midi/T1b-ext/P42at6 | 6 | medium | 22 | 22 | 109 | 18 | n/a |
| midi/T1b-L5 | 6 | high | 30 | 30 | 200 | 21 | n/a |
| midi/T1b-L2 | 12 | medium | 30 | 30 | 176 | 30 | n/a |
| midi/T1b-L3 | 12 | medium | 30 | 30 | 164 | 30 | n/a |
| midi/T1b-ext/P41at12 | 12 | medium | 30 | 30 | 149 | 30 | n/a |
| midi/T1b-L6 | 12 | high | 30 | 30 | 210 | 29 | n/a |
| x38/MG-286 regen claude-tools seed-7 | 6 | low | 25 | 20 | 42 | 25 | n/a |

Copies not counted twice: `R1-B2B4-seg1-copy` (63 cells, all loop_limit; the 63 the disclosure register cites) and
`P3-34-seg1-copy`; `P3-34-r2` repeats P3-34's cells plus one rerun. `evidence/MG-286/...` mirrors `x38/MG-286/...`.

**Local Qwen (qwen/qwen3.8-27b), x38/MG-286 regen local-llm-tools, iterations 6**: seed-2026 30 cells, 27 called
(249 calls), 6 ok (18 response.truncated, 6 loop_limit); seed-7 25 cells, 21 called (205), 6 ok; seed-99 4 cells, 4
called (24), 2 ok.

**Older summaries (no per-cell file read)**: MG-375 reduced, effort low: Claude 0 calls, Qwen 13; MG-375 full 140,
effort low: Claude 0 calls; effort medium with 10 curated tools and a draft-check: 520 calls, 140/140 merged in both
variants, 2.3x cost; MG-286 original Claude + 2 MGL tools: 55/55 ok, 86 calls (git show 0e72a728d~1:docs/lab/paper/
baseline.md:157-161; the recorded fixture `rc1/offline/E44-r2-analysis/.../mg286/cells.jsonl` gives 46 of 55 cells
with a call).

**Decision**: "tools offered" was "tools used" in 100% of Claude medium-effort bench cells counted here (every folder
above), but not at low effort (MG-375: 0 calls; MG-286 regen: 20 of 25) and not always for Qwen (21-27 of 25-30).
So the share must be reported per arm, model and effort, as the rows ask. Rationale: the counts exist in every cells
file; no folder lacks `tool_calls`. Alternative considered: report only the total call count; rejected, a total hides
zero-call cells.

## D2. Do tools change outcomes against plan-only work?

- At an iteration limit of 2, Claude tools cells almost always end at `tool.loop_limit` (1 ok of 227 counted cells in
  the five iteration-2 folders). The limit, not tool use, decides the result; this agrees with rp031-report Limitation
  3 and the RC1 ruling that arm B "measures the registered limit".
- At 6, tools cells ended ok in 16-28 of 22-30 per folder, and in every folder with both arms the tools count was above
  the direct count (9 of 9 folders). The registered T1 report gives the one framed contrast: 54/60 against 35/60,
  +0.317, 90% interval (0.203, 0.423), exploratory, not evidence (research-review-audit/t1-report.md:27-28).
- At 12, 119 of 120 cells ended ok (T1b L2, L3, P41at12, L6).
- Caveats: "ok" is plan acceptance, a process outcome; the direct arm and the tools arm differ in tool-iteration and
  request budget (steer12 OPP-16 as cited in midi-tooluse-evidence.md:91); one host, one model version, tuning briefs.
  No quality, listening or diagnosis outcome was measured in any of these lines.
- MG-375 (whole-song windows): merged counts hit the ceiling (140/140 both variants at medium effort); no outcome with
  a direction was registered. It cannot isolate a tool effect (midi-tooluse-evidence.md:31-36).

**Decision**: the record answers "how often" fully and "does it change plan acceptance" descriptively (yes at limit 6
and above, on tuning briefs, by an unregistered count beside the registered T1 result). It does not answer whether
tools improve music or diagnosis; RQ05 stays blocked for want of a paid run.

## D3. RQ05 and the plan-only windows

- RQ05 (tool-grounded diagnosis) is a blocked arm "needs provider calls" (docs/lab/paper/preregistration.json:62). No
  recorded run covers it. The manuscript says so (manuscript.md:1188-1190). It needs an owner cap: owner row.
- The only recorded diagnosis-tool observation: a diagnosis tool misled on 2 of 4 songs (manuscript.md:906-907).

## D4. Current text that the records contradict

- `src/orchestration/role_tools.cpp:3-4` (current branch, last change f76c8cf14) says MG-375 "measured a benefit of
  read/analyze tools plus a draft check". The records say "measured only, no quality claim" (technical report MG-375
  rows; midi-tooluse-evidence.md:24-26, :54-56). Research cannot edit src/; the fix is already ledgered as MG-2220 (engineering backlog), so no new ask.
- `docs/lab/reference/guides/ai-composer.md:254-258` reports only the reduced MG-375 run (Claude 0 calls) and omits the
  full medium-effort run (520 calls) and the later bench counts (100% of medium-effort Claude cells called a tool). It
  is current user-facing reference text, so the omission is a reopened item (research-owned doc, but outside this
  record's edit rights; handed to the docs owner as a wording fix).

## D5. Wrong-fact study

Design in study-design.md. Decision: three offered arms (no tools; injected facts; interactive tools), wrong-fact cells
planted in both fact-giving arms, analysis by offered arm with the tool-call share beside it, no spend until the owner
sets a cap.

## D6. RP-342 trace labelling (0 USD, recorded runs only, 2026-12-12)

Code book: trace-codebook.md (committed before any label). Labels for all units:
`docs/lab/paper/findings/RP-242-trace-labels.tsv` (334 failed tools cells in 26 distinct folders; off main). Hand
labels for the sample: trace-labels-b.tsv (committed before the rule-based labels ran).

| Arm | Limit | C1 explore-only | C2 check-fix | C4 check-once | C5 bad input | C6 cut-off | C7 other | Uncodable |
|---|---|---|---|---|---|---|---|---|
| claude-tools | 2 | 46 | 14 | 136 | 0 | 0 | 0 | 24 (b5-ab, no saved answers) |
| claude-tools | 6 | 0 | 57 | 0 | 3 | 1 | 1 (cost stop) | 6 (P3-33-e2, answers not in its folder) |
| claude-tools | 12 | 0 | 0 | 0 | 0 | 1 | 0 | 0 |
| local-llm-tools (Qwen) | 6 | 0 | 15 | 0 | 0 | 30 | 0 | 0 |

(The 6 C2 cells of P3-33, whose run ended at a host reboot with no result file, ran at limit 6 by protocol; they are
counted in the limit-6 row.)

- Limit 2: the model spent its first request on `mgl_engines` (C1 and most C4 cells) and had no request left to answer
  after its one check. The limit decides the failure.
- Limit 6: every codable loop-limit failure is C2. The model checked 3-4 changing drafts and never stopped. Tool
  results are not saved, so "the checker kept reporting errors" is an inference from the changing drafts.
- Qwen: two thirds of the failures are output cut-offs (C6), not tool-loop stops.
- Check against causes: 303 of 303 cells with a cause from C1-C6 agree with the recorded error code; 0 disagree.
  C7 (1) and uncodable (30) are not checked.
- Labeller agreement on the 24-cell sample: stage, cause and causing step all 24/24 (Cohen's kappa for cause 1.0).
  **Not independent**: one agent wrote the code book and both label sets, so this checks the code book's consistency
  only. RP-342's two-labeller acceptance is not met.
- Causing step: named for every codable cell. Code book gap: when the only check is on the last allowed request
  (limit 2), there is no later request, so the check's own request is named (noted in the file).
- Replay from the causing step is not run here (that needs a product binary; a lead or engineering task).

**Note, 2026-12-22.** "The limit decides the failure" is too strong for limit 2: in 130 of the 150 limit-2 cells with a check, no draft
was acceptable either (`docs/lab/research-review-audit/rp342-replay-from-cause.md`). For the open case (the only check on the last
allowed request) the causing step is that request. The recorded agreement stays 16 of 22.
