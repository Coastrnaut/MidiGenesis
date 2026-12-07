# RP-001 Baseline inventory (computational-systems paper)

Research lead, 2026-12-02 (US Eastern; repository commits are dated 2026-12-03 UTC). Read-only on the product: no
source, test, spec, ledger or engineering file was changed, no provider was contacted, and nothing was spent. Every
statement below is labelled **observed** (I ran it or read its output evidence), **implemented** (code exists, read),
**tested** (a named CTest or test file exists; I did not re-run the suite), **planned** (roadmap or proposal only) or
**blocked**. "Reported" means the repository says so; "reproduced" means I got the same number by command.

## 1. Pinned source

| Item | Value |
|---|---|
| Pinned SHA (this worktree, branch `research/paper`) | `f30c9b8df05c47f5569f60d12fd0d29c05294b0a` (record(mg-610)) |
| Program baseline in `docs/research.md` | `c1506e00` (14 commits behind the pin) |
| Baseline in `docs/lab/paper/ledger.json` | `5367ddd1` (inconsistent with docs/research.md; the pin above supersedes both for RP-001) |
| Last full gate at a known SHA | MG-610 run `20261203T033829Z` on `8e738030` (clean tree): Release suite 1059/1059 passed, core-only 468/468 |
| Binary used for the commands below | `C:/GIT/MidiGenesis/build/windows-msvc/Release/midigenesis.exe` 0.1.0, sha256 `560c493b8a3c140cfa90a1db8167ee2d46755dcb4a27896e60f23c64281ad010`, built 2026-12-02 23:22 -0500 |

**Caveat on the binary (important for every "reproduced" value).** The main checkout's HEAD is `f30c9b8d` (+ a
`.gitignore` commit `d3ad89ad`), but its working tree carries uncommitted engineering edits
(`src/composer/brief.cpp`, `include/midigenesis/composer/brief.h`, a test and a script; EP-25-style brief parsing).
Running `scripts/docs_check.py` against this binary gives 7 defects that the gate at `8e738030` did not have: three
sample-hash mismatches (ambient_piano, folk_waltz, cool_jazz), the MCP tool count (below) and two `midigenesis_ws`
"not supplied" items (my invocation omitted `--ws`). So this binary is **not proven to be a build of the pinned SHA**.
The paper's frozen manifest needs its own clean Release build of the pinned SHA in an isolated build directory (RP
follow-up), with its executable hashes recorded.

### Commits since c1506e00 (`git log c1506e00..HEAD --oneline`)

| Commit | Subject (abridged) | Relevance to the paper |
|---|---|---|
| f30c9b8d | record(mg-610): gate pass, final reconciliation, release HOLD | Pin; ledger shows 609 pass / 2 blocked; release still held |
| 8e738030 | docs(mg-610): Round 4 handoff, MG-607/609 results, backlog EP-1..EP-26 | Summarizes MG-607 real runs and open engineering proposals; context only |
| 1026d9ed | Merge build/test-consolidation | Test topology changed (see 48614f65); test names stay |
| bf22ee74 | docs(lab): pilot P1a Qwen results | Exploratory evidence for RQ01/RQ17 (refusal rate, tempo override) |
| 47b09270 | evidence(mg-609): native screenshot re-capture | GUI only; not relevant (owner visual review pending) |
| 421ca57a | Merge main from GitHub | None |
| 1a8dd62d | Merge worktree agent | None by itself |
| ba67d563 | docs(research): initialize computational-only paper program | Creates docs/research.md and docs/lab/paper/* (this program) |
| 5367ddd1 | Merge worktree agent | None by itself |
| 29db3740 | fix(gui): stale dock tab strips | GUI only; not relevant |
| ffabd281 | Merge origin/main into build/test-consolidation | None |
| 48614f65 | build(tests): consolidate 732 test programs into three runners | Reproducibility: test executables differ from those named in older evidence; CTest names preserved |
| 8a9285df | fix(ci): print QTest log of failed Qt tests | CI only |
| 718aa013 | fix(ci): hyperv-clean-vm SecureString | CI/packaging only |

No product behaviour that the 20 claims depend on changed between c1506e00 and the pin, apart from test packaging.

## 2. Counts: reported vs reproduced

| Count | README (reported) | Reproduced | Command (main-checkout Release binary) |
|---|---|---|---|
| Catalog strategies | 292 | **292** (also 292 with `--include-disabled`) | `midigenesis strategies \| tail -1` |
| Genre profiles | 52 | **52** | `midigenesis presets \| tail -1` |
| MGL 1 constructs | 126 | **126** = 101 compiled + 9 validated + 16 recorded (110 counted as realized) | `midigenesis mgl coverage --out F` |
| Metrics | 110 | **110** (`mg.metrics.v1`, total 110) | MCP `metrics.catalog` over stdio |
| MCP tools | 69 | **70** tool contracts (65 distinct operations, 5 variants, 0 aliases) | MCP `tools/list` (with and without `--root`); `midigenesis_mcp --print-catalog` also says 70 |
| Role profiles | 20 | **20** | grep of the role table in `src/orchestration/role.cpp` |
| Mutation operators / crossover kinds / arrangement templates | - | 66 / 5 / 108 | `--print-catalog` |
| Sealed holdout / tuning prompts | - | 10 / 30 | `docs/protocol/prompts/{holdout,tuning}.json` |
| Ledger | 610 + MG-611 | 611 records: 609 pass, 2 blocked (MG-010 withdrawn, MG-135 release candidate) | python over `.autonomy/ledger.json` (read-only) |

**MCP discrepancy.** README and `docs/guides/api-mcp-setup.md` say 69; the generated `docs/mcp/tool-catalog.md` and the
live server say 70 (`guide.read`, present in source since MG-197, 2026-11-30). The gate's `docs.check` passed at
`8e738030`, so either the gate binary reported 69 or the difference comes from the dirty main-checkout build. Unresolved;
re-check on the clean pinned build before citing any MCP count. Cite 70 contracts / 65 distinct operations only after
that.

Ledger `real_validation` states: 15 pass, 24 pending, 572 not_applicable. "Pass" in the ledger means the feature's
gate passed; it is not an experimental result.

## 3. Capabilities relevant to claims C01..C20

Status words as defined above. File:line points at the entry function or the guarding check.

| Claim | Capability | Code location | Status | Notes |
|---|---|---|---|---|
| C01 | MGL validate and deterministic compile with seed | `src/mgl/semantic.cpp:403` `validateSemantics`; `src/mgl/compiler.cpp:154` `compile` | **observed**, tested | `mgl validate` on `ep-pilot/01_ignition.mgl`: ok, 0 warnings; two compiles at seed 1 gave byte-identical MIDI (sha256 `670d1f01…`). Tests `cli.mgl_compile_deterministic_midi`, `cli.mgl_compile_deterministic_project`, `test_mgl_compiler` |
| C01 | Direct LLM note output (comparison arm) | `src/orchestration/full_song_workflow.cpp:287` (8-bar windows, `mg.role.result/1` notes) | observed in logs (MG-375) | The only existing "direct notes" path; LLM writes notes per window, not MGL |
| C01/C03 | Real-model benchmark arms (direct MGL, MGL + tools) | `src/evolution/comparative_benchmark.cpp:501` `generateRealArm` | observed in logs (MG-286), tested with mocks (`test_comparative_real_arms`) | Exploratory subset only |
| C02 | Hierarchical plan (sections, arrangement, themes, patches) | `src/mgl/arrangement.cpp`, `src/mgl/timeline.cpp`, `src/mgl/patch.cpp:95` | implemented, tested (78 `mgl`-named CTests) | 16 constructs are "recorded" only (e.g. ENERGY..TO, VARIATION, DEVELOPMENT, VOICING, CADENCE goals) and do not change notes |
| C03 | Procedural engines | `src/generators/` (42 files) | **observed** (292 strategies) | Lab sweep: 5 of 7 lead engines ignore the chord under each note (docs/lab/params) |
| C04 | 20 role profiles; coordinator | `src/orchestration/role.cpp:92..` ; `src/orchestration/coordinator.cpp:29-36` | implemented, tested | The coordinator's runnable list has 9 roles; melody, bass, rhythm, percussion, orchestrator, counterpoint, expression, form and genre specialists never run in the AI song flow |
| C05 | Curated per-role tools (<=20, read/analyze/propose) and tool loop | `src/orchestration/role_tools.cpp`; `src/ai/toolloop.cpp:27` `runToolLoop`; `src/mcp/tool_registry.cpp:263` | **observed** in logs, tested (`core.role_tools`, `core.role_tool_loop_resume`, `test_mcp_role_tools`) | Tool use depends on settings: Claude effort low made 0 tool calls; effort medium made 520 |
| C05 | Diagnosis tools (`evaluate.diagnose`, `score.*`) | MCP registry | **observed** (tools/list), lab-observed (mcp-trial) | mcp-trial: diagnose misleading on 2 of 4 songs |
| C06 | Bounded critique / refinement | `src/orchestration/durable_critique.cpp:80`; `src/evolution/critic_guided.cpp`; `src/evolution/local_refinement.cpp` | tested (`core.durable_critique_standalone`, `test_comparative_benchmark`) | A1 vs A2 offline arms exist (24 proposals per cell) |
| C07 | Transactional edits, stale-revision and lock refusal | `src/workspace/service.cpp:495` (`ws.service.stale`), `:508` (locks); `src/mgl/transaction.cpp:92` | implemented, tested (`test_mgl_transaction`, `test_workspace_lock`, `core.region_locks`) | `midigenesis_ws` exit code 7 = refused (stale, locked) |
| C08 | Decompile, MIDI/MusicXML export | `src/mgl/decompiler.cpp:136,470`; `src/export/package.cpp:189` (MusicXML 4.0) | **observed** (decompile ran with 2 explicit notes on non-carried data), tested (`export.musicxml_xsd`, `midi.roundtrip_probe_*`) | MusicXML drops percussion tracks (announced) |
| C09 | Durable workspace, recovery, archive | `src/workspace/` (`startup_recovery.cpp`, `archive.cpp`, `checkpoint_scheduler.cpp`, `request_journal.cpp`) | tested (`test_workspace_crash`, `core.workspace_recovery_standalone`, `test_fault_archive_portability`; 13 recovery/archive tests) | Checkpoint replay observed in real-run harness (0 replays needed) |
| C10 | Network policy, consent, offline core | `src/qt/netpolicy.cpp:122`; `src/ai/consent_policy.cpp`; `src/ai/privacy.cpp`; ADR 0001 (Qt-free, network-free core) | tested (`test_netpolicy`, `governance.offline_probe_selftest`, `test_consent_policy`, `test_privacy_payload`) | No traffic capture exists as evidence; privacy guarantee not claimed |
| C11 | Provider-neutral factory, Claude + local Qwen | `src/ai/provider.cpp`, ADR 0007; `src/ai/claude_connect.cpp` | **observed** in logs (MG-607 connect, MG-375, MG-286) | Single model versions: `claude-opus-5-5`, `qwen/qwen3.8-27b` |
| C12 | Budget reservation, worst-case preflight, caps | `src/ai/budget.cpp:237`; `src/workspace/provider_budget.cpp:195`; harness hard cap `tests/tools/real_validation.cpp:28` | **observed** in logs (spend.jsonl: 0 cap refusals in real runs; one MG-286 in-memory budget refusal before send), tested (`test_budget`, `core.provider_budget_standalone`) | |
| C13 | Metric registry and validity tooling | `src/analysis/metric_registry.cpp`; `src/analysis/metric_validity.cpp`; `include/midigenesis/analysis/metric_validity.h` | **observed** (110 metrics), tested (`metrics.validity_report`, `oracle.validity_statistics`) | MG-287 negative results, section 4 |
| C14 | Pareto ranking (non-dominated sorting, crowding) | `src/analysis/ranking.cpp:1`; `src/evolution/diversity_search.cpp` | tested (`test_ranking`, `oracle.multiobjective_ranking`) | No Pareto-vs-scalar experiment exists |
| C15 | Harmony context, motifs, themes | `src/mgl/harmony.cpp`, `src/mgl/motif.cpp`; `src/analysis/analysis.cpp:86` `melodyLine` | implemented, tested (`test_mgl_harmony`, `test_mgl_motif`, `test_motif_transforms`) | Analyzer reads only the first LEAD track; `longform.theme_recurrence` reads 0 for MGL songs (themes not tagged) |
| C16 | Groove, rhythm and expression engines/metrics | `src/generators/`, `src/analysis/metric_groove.cpp`, `metric_expressive.cpp` | tested (`test_groove_algorithms`, `test_expression_generation`, `test_metric_groove`) | |
| C17 | Full-song workflow, AI song flow, plan from brief | `src/orchestration/full_song_workflow.cpp:287`; `src/composer/ai_song_flow.cpp`; `src/orchestration/plan_editing.cpp:427` `planBriefText` | observed in logs (MG-375, MG-607, P1a), tested (`core.full_song_standalone`) | P1a: default `Tempo: 120 BPM` line overrides a prose tempo |
| C18 | Album layer | none in product | **planned** (lab proposal only); lab prototype checks in `docs/lab/ep-pilot/build.py` | "No album, setlist or collection concept exists" (pipeline-map) |
| C19 | Originality screening (MG-085) and diversity fingerprints (MG-270) | `src/analysis/analysis.cpp:530-565`; `src/analysis/diversity.cpp:32`; `include/midigenesis/analysis/diversity.h` | implemented, tested (`test_diversity`) | Disclaimer in code: not a legal determination; refuses unapproved references |
| C20 | Seeded reproduction, bundles, governance | `src/export/package.cpp:456`; `src/cli/main.cpp:335` `reproduce` | **observed**: `generate --preset progressive_trance --seed 2026` gave the README's line exactly (160 bars, 7 tracks, 6970 notes); `export` + `reproduce` said "identical canonical MIDI" | Bundle has 18 files here vs README "files=19" (README elides with `...`; not a defect by itself) |

Architecture ADRs: `docs/architecture/adr/0001..0008` (Qt-free network-free core; MGL in core; orchestration state in
core; provider transport in service layer; MCP tool service process; CLI/studio composition; unified provider factory;
workspace single authority) and `docs/round3/adr/0001-workspace.md`. Release: HOLD (OD-4); MG-135 blocked.

## 4. Existing evidence classes

All repository evidence below is **system-specific and exploratory**. None counts toward literature slots, and none
was produced under a paper preregistration.

### 4.1 Lab exploratory results (research lead, offline unless stated)

| Study | What was measured | Key result (metrics are guards, not quality) |
|---|---|---|
| P0 EP pilot (`docs/lab/ep-pilot/REPORT.md`) | 4 hand-written MGL plans (the session itself as planner), 3 seeds, guards + album checks | All 4 tracks pass all guards after <=3 revision rounds (11 plan edits); half the failures were deterministic (role gate ranges, engine register minimums); guard values identical across seeds 1-3 (seeds give no selection signal). Plans written by Claude Code, not an in-app provider: not a matched LLM arm |
| P1a (`docs/lab/p1/RESULTS.md`) | Product `real_validation aisong` with local Qwen on the 4 P0 briefs, 0 USD | 2 of 4 plans refused after one repair (`mgl.sem.duplicate_name` x7; `mgl.arr.too_many_tracks`); both accepted songs at 120 BPM instead of 92/84 (brief tempo overridden); no bass; 94% of output tokens were reasoning; 0 role tool calls. Claude arm (C1, C2) ran 2026-12-03 after the EP-25 fix (08892d1e): 1.211896 USD of the approved 1.50 (main commits b5474266 and 4fd52255) |
| Parameter sweep (`docs/lab/params/REPORT.md`) | 2,592 + 96 offline runs of 7 lead engines in 4 songs | Only `search_cadence_target` (phrase_bars 4, density 0.55-0.6) meets the target; 5 engines are chord-blind (strong-beat chord tones 0.50-0.60); fractional integer params silently truncated; `phrase_bars=3` in 3/4 fails deterministically |
| Song trial 1 (`docs/lab/songs/TRIAL.md`) | 4 songs x (AI-written THEME vs engine lead), seeds 1-3 | AI-written themes: strong-beat chord tones 0.99-1.00 vs engine 0.44-0.77; analyzer reads only first lead track; `theme_recurrence` reads 0 for MGL songs. **Contains a mention of owner ratings: excluded (4.4)** |
| MCP trial (`docs/lab/mcp-trial.md`) | One agent session improving 4 corpus songs via MCP only | 7-9 calls suffice when primed (16-30 cold); a gamed candidate scored "in band" on every objective (A4/G4 oscillation); `evolve_refine` results cannot be kept; 12 tool defects listed |
| Pipeline map (`docs/lab/pipeline-map.md`) | Source reading at a52136ad | 9 of 20 roles run in the AI song flow; no album layer; unrealized constructs |

### 4.2 MG-287 metric validity study (negative results; `docs/metrics/validity-study.md`, data `validity-study.json`, CTest `metrics.validity_report`)

Material: 36 original synthetic pieces (MG-273; three styles) + the MG-286 tuning report. No human data
(human correlation and inter-rater reliability are tooling-only, verified on synthetic data; blocked, out of scope).

- **Invariance** (tempo x1.3, velocity x0.82): passes for known values; `rhythm.accent_alignment` moves up to 0.046
  under velocity scaling (within its 0.05 tolerance). **O3 `longform.energy_arc_fit` is unknown on all 36 pieces**
  (counted as failures).
- **Known groups** (seeded pitch shuffle; pass needs >=70% lower, exact Wilcoxon p<=0.05, r<0):
  O4 phrase development **fail** (69% lower, 11 unchanged; r -1.00, p 6.0e-8); O5 gap fill **fail, wrong direction**
  (rises; 33% lower, mean +0.262, r +0.67 [+0.37, +0.88], p 2.5e-4); leap recovery **fail** (19% lower, r +0.29
  [-0.11, +0.68], p 0.15); chord-tone ratio pass (100%, mean -0.456); O1, O2, accent alignment unchanged as expected;
  O3 inconclusive.
- **Gaming** (single-metric random mutation, 40 proposals, 6 pieces): leap recovery **gameable** (mean +0.232, max
  +1.000, others -0.029); accent alignment **gameable** (+0.159, others -0.038); O4 and O5 inflatable (+0.222,
  +0.150); O1-O3 "resistant" only because no operator reaches them. Both gameable metrics are in the MG-286 critique
  fitness.
- **Rank stability** of MG-286 arm rankings: originally only O3 stable; after the MG-290 re-run (87-90 cases)
  bootstrap agreement O1 0.55, O2 1.00, O3 0.51, O4 0.81, O5 0.49, so only O4 is a stable full ranking.
- **11 failures** recorded in total; conclusion: every studied metric remains diagnostic, none is a quality proxy.

Related offline benchmark (MG-286 tuning set, `docs/benchmarks/round2-comparative-tuning.md`, 0 USD): A1 (MGL +
critique) vs A0 (round-1 procedural) on primary O3: mean -0.152, r -0.920, Holm rejected, **opposite to the
preregistered H2**; A2 vs A1 (critique removed) on O3 not distinguishable from zero; O1/O2 unknown for MGL arms (no
chord map). Holdout evaluation never run (sealed, owner-run).

### 4.3 Real provider runs (owner-approved, engineering session; read from logs, keys not opened)

Spend source: `.autonomy/evidence/real-runs-20261201/spend.jsonl` (2,843 lines) and `spend.md`. Price: Opus 5.5
input 4 / output 20 USD per MTok (official page, read 2026-12-01). Models: `claude-opus-5-5` (API), `qwen/qwen3.8-27b`
(LM Studio, loopback, 0 USD).

| Target | Claude requests | Claude USD | What was measured |
|---|---|---|---|
| MG-496 smoke, MG-494 resume | 2 + 3 (1 outcome unknown, charged at worst case 0.034265) | 0.041 + 0.069 | smoke and durable tool-loop kill/resume |
| MG-375 reduced (7 provider windows of 140) | 40 | 1.337 | plan_only vs tool_use, effort low: Claude 0 tool calls; Qwen 13 |
| MG-286 real benchmark arms | 334 | 13.016 | Claude direct MGL 54 ok / 2 failed, Claude + 2 MGL tools 55/0 (86 tool calls); Qwen direct 46/13, Qwen + tools 28/30 (398 requests, 6.5 h). Matched subset of tuning prompts, one sample per cell |
| MG-375 full 140 windows, effort low | 393 | 14.769 | Claude plan_only 137 merged / 3 quarantined; tool_use 132/2/6 failed, **0 tool calls**. Qwen (66k ctx, 0 USD) plan_only 104 merged / 36 failed, tool_use 70/70 (391 tool calls; failures mostly output cut off by reasoning) |
| MG-375 full, effort medium, 10 curated tools + draft-check | 627 | 32.480 | plan_only 140/140 merged (9.46 USD); tool_use 140/140 merged, 520 tool calls (21.72 USD, 2.3x); 83 of 101 metrics differ; one run per variant |
| MG-607 connect + AI song | 1 models request + 23 | 0.530 | Claude: 22 role calls, 35 tool calls, 1 proposal applied, **20 bars** for a 60 s brief, 7 tracks. Qwen: 10 requests, 0 tool calls, 2 proposals applied, 30 bars, 5 tracks; 7,524 of 8,208 output tokens reasoning |
| **Total Claude** | ~1,425 | **62.24** (62.207 from reported usage + 0.034 worst case) | Cap history: 10 -> 30 -> 79.23 USD; MG-607 cap 71.71 |

The research P1 cap (total 63.741685 USD, i.e. +1.50) was used after this baseline was written: P1 Claude runs C1/C2 ran on 2026-12-03 for 1.211896 USD (main commits b5474266 and 4fd52255; summary in experiments.md §4). All runs:
single model version, one run per variant (two for MG-375 reduced Claude), no quality claim, explicitly exploratory
in their own notes. They can be cited only as exploratory system observations (feasibility, failure modes, cost, tool
use rates), not as confirmatory comparisons.

### 4.4 Human-study items: OUT OF SCOPE, must not be cited as evidence

- MG-285 human study: `docs/protocol/human-study/status.json` = owner-blocked, **0 participants, 0 ratings**.
- MG-284 blind-listening packages, Bradley-Terry preference model, per-task preference feedback: tooling only.
- MG-287 human correlation / Krippendorff alpha: tooling verified on synthetic data only.
- Owner informal ratings mentioned in `docs/lab/songs/TRIAL.md` ("owner's first ratings, pairs 01-04") and listening
  sets in `out/`: informal, excluded.
- MG-119, MG-070..075 and other human gates: not_applicable by owner decision; MG-609 owner visual review pending.
- MG-606 "scripted journeys" are labelled scripted, not human usability: may be cited only as automated UI checks.

### 4.5 Literature state

`docs/lab/paper/evidence-register.json`: status empty-awaiting-verification, 0 works, 0 links. Seed list has 5
entry points (ComposerX, MuseCoco, ChatMusician, ByteComposer, an evaluation survey), not verified. The engineering
source register (`docs/research/source-register.md`) references about 589 distinct S-IDs; reuse only after
independent verification. `access-probes.jsonl` (8 lines) and `evidence/literature/` are untracked RP-002 work in progress.

> Update 2026-12-03 (later): superseded. The regenerated register counts 366 of 460 proposed links (292 distinct
> works); 80 of 80 reasons have at least 2 counted links, 76 have at least 3, and 8 have no counted direct link
> (`validation-report.md`, `claim-evidence-matrix.csv`).

## 5. Feasibility of RQ01..RQ20 tests

Offline = existing binaries, 0 network, 0 USD (`midigenesis`, `midigenesis_ws`, `midigenesis_mcp` over stdio,
`compare_tool`, `validity_tool`, `metric_tool`, `real_validation --mock yes` for connect/aisong, `real_validation
fullsong --variant offline`). Provider = needs Claude spend and/or LM Studio time (new owner authorization and cap).
Existing logs may supply exploratory, non-preregistered data for provider arms.

| RQ | Feasibility | Offline command family / blocker |
|---|---|---|
| RQ01 plan-and-compile | **Partial**: engines-only and MGL-compile arms offline; direct-LLM and LLM-plan arms need provider (MG-286/MG-375 logs exploratory) | `midigenesis generate --preset/--prompt --seed`, `mgl validate`/`compile --seed`, `analyze`; `compare_tool run` (A0-A3) |
| RQ02 hierarchical vs flat | **Offline** at compiler level with research-authored fixture plans (flat vs sectioned MGL); LLM-authored plans need provider | `mgl validate/inspect/compile`, `analyze` (sections, structure adherence) |
| RQ03 procedural engines | **Partial**: engine families fully offline; direct-LLM comparator needs provider | `midigenesis strategies`, `catalog ID`, `preview ID --param --seed`, `pipeline`, `analyze` |
| RQ04 role specialization | **Needs provider** (mock tests plumbing only); also limited by 9-of-20 roles in the coordinator | `real_validation aisong --mock yes` for harness dry runs only |
| RQ05 tool grounding | **Partial**: seeded-fault construction and tool facts offline; LLM diagnosis needs provider | `midigenesis_mcp` stdio (`evaluate.diagnose`, `evaluate.gate`, `score.*`), `analyze` |
| RQ06 bounded revision | **Offline** for algorithmic critique vs none vs uniform random matched proposals (A1/A2/MG-281 baseline); LLM critique needs provider | `compare_tool run` (tuning set only), MCP `evolve.refine`/`evolve.search` |
| RQ07 transactional edits | **Offline** | `mgl patch --dry-run`, `mgl revision`; `midigenesis_ws command` (stale/locked -> exit 7); MCP `edit.*`, `candidate.*`; state hashes via `midigenesis_ws export --format json` |
| RQ08 interoperability | **Offline** | `mgl compile` -> `mgl decompile` -> `mgl compile`; `midi-export`, `export` (MusicXML), `validate`, `midigenesis_ws import/export` |
| RQ09 persistence | **Offline** (crash injection via existing fault tests; archive roundtrip) | `midigenesis_ws create/import/export/history/health/validate`; existing CTests `test_workspace_crash`, `test_fault_archive_portability` |
| RQ10 local-first | **Offline** (canary payloads, offline probe, process-level traffic observation of CLI/MCP) | `governance.offline_probe_*`, `test_netpolicy`; run CLI/MCP under a network monitor. No privacy guarantee |
| RQ11 provider comparison | **Needs provider** for new matched data; existing MG-286/MG-375/MG-607 logs usable as exploratory only | — |
| RQ12 resource governance | **Offline** with mocks + existing logs | `real_validation aisong/connect --mock yes`; reanalysis of `spend.jsonl` and `wire.jsonl`; budget CTests |
| RQ13 metric validity | **Offline** | `validity_tool check`; `analyze` on seeded corruptions (shuffle, transpose, tempo/velocity scale); `metric_tool snapshot` |
| RQ14 multiobjective | **Offline** | candidate pool from seeds/strategies; MCP `evolve.search`/`evolve.rank`/`evaluate.compare`; scalar = `analyze` composite |
| RQ15 harmony and motif | **Partial**: engine leads and research-authored THEMEs offline (lab songs/params scripts); in-app AI hooks need provider | `mgl compile`, `analyze`, `docs/lab/songs/fit.py`, `docs/lab/params/sweep.py` |
| RQ16 rhythm and expression | **Offline** | `preview ID --param K=V --seed`, `mgl compile` with groove/expression params, `analyze` (timing, density, velocity) |
| RQ17 full-song structure | **Partial**: section-plan compile offline; LLM plans need provider; sealed holdout `docs/protocol/prompts/holdout.json` is reserved for the owner-run round-2 evaluation (`compare_tool final-evaluation --confirm-sealed-run`) and must not be reused without owner decision, so the paper needs its own new holdout | `mgl compile`, `analyze`, `real_validation fullsong --variant offline` |
| RQ18 album structure | **Blocked in product** (no album layer); offline only as lab-script checks on authored plans; shared-bible LLM arm needs provider | `docs/lab/ep-pilot/build.py` style checks over `mgl compile` + `analyze` |
| RQ19 originality risk | **Offline** with synthetic positive/negative controls (transposed/tempo-changed copies, unrelated pieces) and approved original references | MG-085 screening and MG-270 fingerprints are in core; exposure via `analyze` / `metric_tool` needs checking (no dedicated CLI verb found) |
| RQ20 reproducibility | **Offline** | clean pinned build; `generate`/`mgl compile` twice -> hash compare; `export` + `reproduce`; `ctest -R "cli.reproduce|cli.mgl_corpus_reproduce"` |

Summary (20 RQs): offline 12 (RQ02, 06, 07, 08, 09, 10, 12, 13, 14, 16, 20, and RQ19 once its screening entry point
is confirmed); partial 5 (RQ01, 03, 05, 15, 17: offline arms only); provider-only 2 (RQ04, RQ11); blocked 1 (RQ18,
no album layer in the product).

> Update 2026-12-03: this baseline describes the build of its date. An album layer (`midigenesis_ws album`,
> MG-629/630) has since been merged on `main` (not yet gated, not evaluated), so RQ18's offline arm no longer needs a
> product change; see deviations.md item 17.
>
> Update 2026-12-03 (later): the "not yet gated" status above is superseded. On `origin/main` ef73eb90 the
> engineering ledger records 28 of 32 Round 5 features (MG-612..643) as pass, MG-629/630 among them, at the batch gate
> of 2026-12-03; MG-638, MG-639 and MG-643 are pending and MG-642 is in progress. Passing a gate is not an evaluation:
> the album layer is still not evaluated here.
>
> Update 2026-12-03 (latest): on `origin/main` b7fdcf55 the engineering ledger records 29 of 32 Round 5 features as
> pass (MG-642 recorded pass); MG-638, MG-639 and MG-643 are pending.
>
> Update 2026-12-03 (node alignment): RQ19 is held to node C19. The library screen flags near-literal overlap of a
> track's top line with approved references at an unmeasured error rate; no shipped GUI, CLI or MCP path runs it, and
> it is not overlap-risk assessment or proof of originality. <!-- node: C19 --> RQ18 is held to C18: an album plan
> could state and check album-level constraints; perceived coherence and diversity are not claimed. <!-- node: C18 -->

## 6. Open items for later RP tasks

1. Build the pinned SHA cleanly in an isolated directory; record executable hashes; re-check the MCP count (69 vs 70)
   and the three sample hashes.
2. Decide a paper-specific holdout (new briefs) instead of the sealed round-2 holdout.
3. Confirm an entry point for MG-085 originality screening (RQ19).
4. Any provider arm (RQ01, 03, 04, 05, 11, 15, 17, 18) needs a new owner-approved cap; until then use existing logs
   as exploratory and label the arms unavailable.
