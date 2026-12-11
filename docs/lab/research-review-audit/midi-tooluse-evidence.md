# Tool use per MIDI song: in-repo evidence and code facts (research helper, 2026-12-09)

Question (owner, via the PM): is tool use worth more spend per MIDI song, and at what step limit? This note covers
only the evidence already in the repo and the code at the frozen commit 3190b5597. It computes no outcome value and
opens nothing under MidiGenesis-out. Evidence folders under `.autonomy/evidence/` were not opened. Facts that rest
only on them are marked **unverified**.

## 1. MG-375 (Round 3, plan-only vs tool-use)

**Design (spec and plan)**
- The task is a five-minute, seven-track reference study. It is cut into 140 tasks, one track in one 8-bar window
  inside one section (specs/375-mg-375-full-song-workflow/spec.md:155-158; docs/lab/engineering/rounds/round3/research/mg-375-full-song-workflow.md:18).
- The reference is progressive_trance, 128 BPM, D minor, seed 2026 (spec.md:155; plan.md:10).
- The outcome is a comparison on "final symbolic metrics, repair turns, calls and cost" (spec.md:10-11, :74-77;
  FR-005 at spec.md:123-125). It is a 101-metric vector with no registered direction and no primary metric
  (docs/lab/paper/baseline.md:160). No quality or listening outcome exists (mg-375 research note :23).
- Tools in the spec: the three read-only MG-374 evaluation tools (metrics, diagnose, compare) (spec.md:35-36).

**Real runs (all Claude Opus 5.5, one run per variant)**

| Run | Plan-only | Tool-use | Tool calls | Cost | Source |
|---|---|---|---|---|---|
| Reduced, 7 of 140 windows, effort low | (not split in the docs) | (not split in the docs) | Claude 0, Qwen 13 | 1.337 USD, 40 requests | baseline.md:157 |
| Full 140, effort low | 137 merged / 3 quarantined | 132 merged / 2 quarantined / 6 failed | **0** | 14.769 USD both variants | baseline.md:159; technical-report.md:1431 |
| Full 140, effort medium, 10 curated tools + draft-check instruction | 140/140 merged, 9.46 USD | 140/140 merged, 21.72 USD (2.3x) | 520 | 32.480 USD, 627 requests | baseline.md:160; technical-report.md:1433 |
| Qwen 3.8-27b, local, 66k context | 104 merged / 36 failed | 70/70 | 391 | 0 USD | baseline.md:159 |

- "83 of 101 metrics differ" between the medium-effort variants, with no direction or size stated (baseline.md:160).
- The records say "measured only, no quality claim" (docs/lab/engineering/release/final-reconciliation.md:332;
  docs/lab/engineering/reports/feature-evidence.md:406). Baseline.md calls every run here exploratory: "one run per
  variant ... no quality claim", citable only as feasibility, failure modes, cost and tool-use rates (baseline.md:164-167).
- Tool iteration limit used: no doc names it. In the frozen code, `fullsong` calls `ai::runToolLoop(guarded, req, tools)`
  with default options (src/orchestration/full_song_workflow.cpp:401 at 3190b5597), so 8 provider calls per window and
  8 tool calls per turn (include/midigenesis/ai/toolloop.h:52-53). It has no command-line flag. That the 2026-12-02
  runs used the same default is **unverified** (they ran on an earlier build).
- Tools offered in the medium run: "10 curated read/analyze tools" (final-reconciliation.md:332). In frozen code that
  is the 3 critique tools plus the `--rich-tools yes` window tools (full_song_workflow.cpp:396-399;
  tests/tools/real_validation.cpp:2029, :2041-2044, :1694). The exact list of 10 is **unverified** (it is in
  `.autonomy/evidence/MG-375/README.md`, not opened).
- Repair budget: `--repairs` default 2 in both variants (real_validation.cpp:2030).

**Is "cost up, no measured benefit" robust?** No. It is an underpowered null, not a negative result.
- n = 1 song per variant per configuration (baseline.md:160, :165).
- The one outcome with a pass/fail meaning (windows merged) is at the ceiling, 140/140 in both medium variants. The
  steer12 review says the same: "The ceiling hides any merge difference" (steer12-opp-10-18.md:166).
- The metric vector has no registered direction. "83 of 101 differ" says nothing about better or worse.
- The cost ratio (2.3x) is a single run and is the only robust-looking number. It is still one sample.

**Confounds**
- Effort differs between the two Claude configurations (low: 0 tool calls; medium: 520). The low-effort tool arm is
  not a test of tool use, because tools were never called (baseline.md:159).
- The medium run adds both more tools (10, not the spec's 3) and a draft-check instruction. Frozen code gives plan-only
  a matched "check your draft against the rules" text (real_validation.cpp:2019-2027), so the prompts differ only in
  the tool wording. Whether the 12-02 build had the same matched text is **unverified**.
- One reference song, one seed (2026), one style (spec.md:155).
- The task is per-window note writing in an 8-bar slot (full_song_workflow.cpp:169-185), not whole-song planning.
  This is a different task from the RC1 bench and aisong routes.
- A code comment disagrees with the records: src/orchestration/role_tools.cpp:3-4 (3190b5597) says "MG-375 measured a
  benefit of read/analyze tools plus a draft check". The records say no quality claim (final-reconciliation.md:332).
  The comment overstates. docs/lab/engineering/rounds/round4/role-toolsets.md:105 has the cautious wording.

## 2. RC1 / RP-031 arm B (claude-tools)

- Arm B command: `bench --arms claude-tools --repairs 1 --tool-iterations 2 --a4 no --effort medium`
  (docs/lab/paper/v2/rp031-stage1-commands.md:44, :50). Its tools are `mgl_check` and `mgl_engines`, read-only
  (docs/lab/paper/v2/paid-supplement-draft.md:97; src/evolution/comparative_benchmark.cpp:452-511). The request
  bound is 4 (rp031-report.md:316).
- loop_limit failures:
  - Stage 1: 6 of 6 cells ended with `tool.loop_limit` (rp031-stage1-commands.md:232-234; rp031-report.md:334-336).
  - R-1 (B seeds 2-4): "The 63 completed cells all ended with `tool.loop_limit`" (rc1-disclosure-register.md:491-492).
  - So 69 of 69 recorded arm B cells hit the limit. Every arm B cell is a failure, 0 under ITT.
- Rulings:
  - "Arm B as registered" (15883d90a): keep `--tool-iterations 2`; loop_limit cells are failures, 0 under ITT; any
    change to arm B is an owner decision, not made (rp031-stage1-commands.md:232-234; rp031-report.md:105-106, :316).
  - Limitation 3: "arm B measures the registered limit, not tool use in general" (rp031-report.md:334-336).
  - Spend plan 2.4 says don't loosen B as a supplement. The only motive is the observed failure, so it would not be
    outcome-blind. A looser B is a Round 8 design item (rc1-supplement-spend-plan.md:111-119).
  - R-1's plan was not changed after the outcomes were seen (rc1-disclosure-register.md:492).
  - FB-018: at the limit, send one final request with tools withheld (MG-1101, Round 8 wave 4, never on the frozen
    build) (docs/lab/paper/findings-backlog.md:266-277).
- Cost: largest stage-1 cell A 0.164776, B 0.119724 USD (rp031-stage1-commands.md:144-145;
  rc1-supplement-spend-plan.md:44-47). OPP-16 reads this as "tools were not dearer" (steer12-opp-10-18.md:167-170, :254-255).
  - Caveat (inference from code, not a measured fact): B is cheaper because it fails early. A `tool.loop_limit` ends
    the cell with no repair request and no final answer (comparative_benchmark.cpp:578-583). So B's cost is the cost of
    2 calls that produce nothing, not the cost of a finished tool-use plan. It is not evidence that tool use is cheap.
  - OPP-16 also notes A and B differ in repair and iteration budget, so A vs B is descriptive, not matched
    (steer12-opp-10-18.md:173).
- Older contrast (different build, **iteration setting not recorded in docs/lab**): MG-286 "Claude + 2 MGL tools"
  had 55 accepted / 0 failed with 86 tool calls (baseline.md:158; technical-report.md:1428). If that run used the bench
  default of 6 (comparative_benchmark.h:157 at 3190b5597), it suggests the 2-iteration limit, not tool use, causes the
  RC1 failures. The setting is **unverified**.

## 3. Code facts at 3190b5597

**src/ai/toolloop.cpp**
- `maxIterations` is clamped to 1..32 (:66). Each iteration is one provider call (`provider.send`, :87) or a
  replayed saved answer (:75-79). The loop runs at most `maxIterations` iterations (:71).
- An `end_turn` answer ends the loop with success (:111-117). A `tool_use` answer runs the tools and loops again
  (:118, :143-188). A `pause_turn` uses an iteration too (:119-124).
- When iterations run out the loop fails with `tool.loop_limit`, "the tool loop reached N provider calls" (:190).
  There is no final call with tools withheld.
- Per-turn cap: more than `maxToolCallsPerTurn` calls in one turn fail with `tool.too_many_calls` (:132-133).
  Default 8 (include/midigenesis/ai/toolloop.h:53). Invalid tool inputs: more than `maxInvalidInputs` (default 2,
  toolloop.h:54) fails the loop (:152-153).
- So with limit 2 the model gets one round of tool results and must answer in the second call; any further tool
  request ends in loop_limit.

**bench --tool-iterations**
- Default 6 (tests/tools/real_validation.cpp:2262; comparative_benchmark.h:157). Range 1..32, else `bench.bad_config`
  (comparative_benchmark.cpp:421). Used only by the tools arm (comparative_benchmark.cpp:559, :574-576).
- Dry-run worst case: requests = (1 + repairs) x tool-iterations (real_validation.cpp:2285). For RC1 B: (1+1) x 2 = 4.
- A loop failure ends the cell without a repair (comparative_benchmark.cpp:578-583). A repair is sent only after an
  answer that fails the MGL compiler (:600-605).

**real_validation aisong (cmdAiSong, real_validation.cpp:2803-3215)**
- Step 2, the plan: the MG-593 planner, at most one repair, no tool loop (:2969-2972). No planner source is in the
  list of files that call `runToolLoop` or a role runner (git grep at 3190b5597).
- Step 4, generation: the coordinator runs with the MG-611 role tool loop on (:3025, :3045-3101).
- Roles: aisong sets no role list and no brief (`cfg.` fields at :3096-3101), so the default session roles apply:
  harmonic_analyst, rhythmic_analyst, mix_texture_reviewer, music_theorist, independent_critic, revision_specialist,
  plus reviewer (src/orchestration/coordinator.cpp:33-44, :125-130, :159-170). revision_specialist and reviewer never
  call a provider (src/orchestration/role_tools.cpp:84, :92).
- Tools per role (role_tools.cpp at 3190b5597):
  - harmonic_analyst: song.summary, song.harmony, song.notes, song.metrics, metrics.catalog, guide.read, draft check (:85-86).
  - rhythmic_analyst: song.summary, song.notes, song.sections, song.metrics, metrics.catalog, rhythm.accent, draft check (:87-88).
  - mix_texture_reviewer: song.summary, song.sections, song.notes, song.metrics, metrics.catalog, arrangement.templates, draft check (:89-91).
  - music_theorist: song.summary, song.harmony, song.plan, song.metrics, harmony.substitute/voicing/cadence/modulation,
    guide.read, draft check, the session propose tool, plus song.read and song.propose (workspace-only) (:39-41).
    The propose tools only stage proposals; they are not read-only.
  - independent_critic: song.summary, song.sections, song.notes, song.harmony, song.motifs, song.metrics,
    metrics.catalog, guide.read, draft check, song.history (workspace-only) (:81-83).
  - Whether the workspace-only entries are offered in aisong's binding is **unverified**.
- Iteration limit: `RoleToolPolicy::maxTurnsPerRole` defaults to `kDefaultRoleToolTurns` = 4, clamped 2..8
  (include/midigenesis/orchestration/role_tool_session.h:29-31, :43; src/orchestration/role_tool_session.cpp:13).
  aisong never sets it (no `maxTurnsPerRole` in real_validation.cpp). The coordinator gives a role
  min(max(providerCallsPerRole=1, 4), session calls left, max(2, fair share)) calls (coordinator.cpp:505-506;
  coordinator.h:57). `askProvider` then sets `opts.maxIterations = min(4, calls left)` (src/orchestration/role.cpp:364-369).
  With `--max-calls 32` (default, real_validation.cpp:3098) and 5 provider roles the fair share is above 4, so the
  limit is 4 (inference from the formula).
- durable_role_loops.cpp:87 is the GUI composer session path (src/gui/composer_session.cpp:344), not aisong. aisong has
  its own runner and passes the same `opts` into `ws::runDurableToolLoop` (real_validation.cpp:3080-3093).
- Settable from the aisong command line? No. aisong reads only duration, brief, brief-id, effort, key-file, local-url,
  mock, mock-script, model, out, provider, target, work, max-calls, max-tokens, plan-max-tokens, timeout, seed, hints,
  dry-run, repo and keep-copy (:2749-2802, :2803-3215). `--max-calls` caps the whole session, not the per-role turns.
- At the limit: `askProvider` returns "tool loop failed: tool.loop_limit after N call(s)" (role.cpp:388-390). The aisong
  runner records it in `tool_loop_failures` (real_validation.cpp:3068-3070, :3144). The role then keeps its offline
  result: analysts and theorist mark provenance Offline with the reason and drop the commentary
  (src/orchestration/specialist_util.cpp:145-164; src/orchestration/theorist.cpp:444-462). The song continues. Exit
  code is 0 unless the session status is Failed or the wire halted (real_validation.cpp:3212-3213). So a role loop
  limit does not fail the song. It silently (in the exit code) loses that role's model input. It is visible only in
  the output JSON.
- Note: in this default role set the model's role output is commentary, at most 400 output tokens
  (specialist_util.cpp:144; theorist.cpp:443). The music comes from the LLM plan realised by the engines. The
  theorist's proposal is built offline from its review (theorist.cpp:467-475). So aisong's role tool loops mostly
  shape commentary and staged proposals, not the notes (inference from code; not run).

**Frozen commands that make whole songs with a configurable tool limit**
- `bench`: yes. Each tools-arm cell is a whole MGL plan compiled into a composition (comparative_benchmark.cpp:590-598),
  with `--tool-iterations` 1..32. Tools are only `mgl_check` and `mgl_engines`.
- `fullsong`: makes a whole 140-window song with tools, but the limit is fixed at the default 8 (no flag).
- `aisong`: whole song, limit fixed at 4 per role, not settable.
- `production`: no tool flag in its option reads (real_validation.cpp:4290-4480); no tool loop found there.
- `studio` role run (src/mcp/studio/studio_roles.cpp:167-170) takes a turn count but is mock-only (`is_mock` true,
  `live` false, :147-148). The studio autonomy loop's `max_iterations` (src/cli/studio_auto.cpp:202, :354) is the
  revision loop, not a tool loop.

## 4. What this means for the owner's question

- No in-repo evidence shows a musical benefit of tool use at any limit. MG-375 is one run per variant with the merge
  outcome at the ceiling; RC1 arm B fails every cell at limit 2.
- The only repeatable fact is cost: tool use cost 2.3x in the one matched MG-375 run (baseline.md:160).
- The RC1 "tools cheaper" figure comes from cells that stopped at the limit with no answer. It should not be read as
  tool use being cheap.
- A step limit of 2 is too low for the bench tool arm (69/69 loop_limit). The frozen binary can test 4, 6 or 8 only
  through `bench --tool-iterations` (plans only, 2 MGL tools). It cannot vary the limit in aisong or fullsong.

## 5. Extra question: role max_tokens 400 and the per-role limit 4 in aisong (code at 3190b5597)

The trace helper reported that stage-2 aisong role tool-loop requests carried max_tokens 400 (491 requests, 73 ended at
exactly 400 output tokens, 70 of them as `response.tool_input` failures). That count is the trace helper's. It was
not rechecked here.

**(1) Where the 400 is set, and whether an aisong option changes it**
- It is a bare literal, not a named constant:
  - `req.maxTokens = std::min(ctx.budget.maxOutputTokens, 400);` in src/orchestration/specialist_util.cpp:144 (the
    commentary request shared by the analysts: harmonic, rhythmic, mix/texture).
  - The same line in src/orchestration/theorist.cpp:443 (music_theorist).
  - independent_critic uses 800 for its critic-diff request (src/orchestration/independent_critic.cpp:189).
- The tool loop reuses that request. `askProvider` only lowers it: `min(req.maxTokens, budget.maxOutputTokens)`
  (src/orchestration/role.cpp:345), then `min(..., caps.maxOutputTokens)` (role.cpp:349). The loop sends the same
  `req` on every turn (src/ai/toolloop.cpp:87, :185-186). So every turn of a role's tool loop, including turns that
  must hold a tool call's JSON input, is capped at 400.
- Further caps can only make it smaller: the role budget default `maxOutputTokens = 1024`
  (include/midigenesis/orchestration/role.h:47), trimmed to session tokens left (coordinator.cpp:476), with
  `outputTokensPerSession = 8192` (coordinator.h:59), which aisong does not set (real_validation.cpp:3096-3101).
- No aisong option changes it:
  - `--max-tokens` sets the provider ceiling (see item 3). It only enters as a `min`, so it can lower 400 but never
    raise it.
  - `--plan-max-tokens` goes only to the planner (real_validation.cpp:2972).
  - `--max-calls` sets session calls (:3098).
  - `--effort` goes to the Claude config (:2886).
  - `--duration` sets the brief length (:2815).
  - None of them reaches specialist_util.cpp:144 or theorist.cpp:443.
- The dry run already shows the fixed size. Its role worst case is computed from `kDryRoleFixedTokens + 400` input
  (real_validation.cpp:2836, :2849). That is the input side, not the output cap.

**(2) Where the per-role limit of 4 is set, and whether an aisong option changes it**
- `kDefaultRoleToolTurns = 4` (include/midigenesis/orchestration/role_tool_session.h:29) is the default of
  `RoleToolPolicy::maxTurnsPerRole`, clamped to 2..8 (role_tool_session.h:43; src/orchestration/role_tool_session.cpp:13).
- aisong builds the policy at real_validation.cpp:3046 and never sets `maxTurnsPerRole`.
- The coordinator offers the role `min(max(providerCallsPerRole=1, 4), session calls left, max(2, fair share))` calls
  (coordinator.cpp:505-506). `askProvider` sets `opts.maxIterations = min(4, calls left)` (role.cpp:364-369).
- Only `--max-calls` touches it (clamped 0..32, default 32, real_validation.cpp:3098). It can lower a role's limit when
  the session budget runs low. It can never raise it above 4. No option sets the per-role value.
- The 32 per run is the `--max-calls` default (real_validation.cpp:3098).

**(3) What `--max-tokens` controls in aisong**
- The value is read at real_validation.cpp:2822: default 8192 for Claude, `kLocalMaxRequestOutputTokens` for local.
  It is stored in `cb.maxTokens` at :2885.
- `ChainBuilder::init` copies it into `ps.limits.maxOutputTokens` and `cc.maxTokens` (real_validation.cpp:1287, :1294;
  local path :1230).
- `cc.maxTokens` becomes the provider's reported `capabilities().maxOutputTokens` (src/qt/claude.cpp:49). For role
  requests that is only a ceiling (role.cpp:349), so with 8192 it has no effect on the 400.
- It is also the default for `--plan-max-tokens`, so the plan request gets 8192 unless that flag is given
  (real_validation.cpp:2972). This matches the reported 8192 on plan calls.
- It sizes the dry-run worst case (:2836, :2850).
- `ps.limits.maxOutputTokens` also feeds the budget layer's output-token limit (src/ai/budget.cpp:318, :407-408).
  Whether that limit is per request or cumulative over the run is **unverified**.
- In short: `--max-tokens` is the plan's default size and a ceiling on every request. It does not set the role
  request size, which is fixed at 400 in code.
- Consequence for the question: a higher tool limit in aisong would not help while each turn is capped at 400. A
  tool call cut at 400 fails as `response.tool_input`, so a role's loop fails before its step limit matters.
  Raising the 400 needs a code change (Round 8). The frozen binary has no flag for it.
