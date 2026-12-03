# Round 6 inventory: paper claims vs software vs gaps (RP-158)

Research document, 2026-12-03. Research side, read-only on product code. It is a planning input for the Round 6 grand
plan (RP-159..RP-162), not a commitment, and not a quality judgement. Round 6 stays backlog until the owner starts it.

- **Pinned revision for every `path:line`:** `089194fa` (branch `claude/research-round6-plan-582249`, research/paper line).
- **Paper sources per claim:** `docs/lab/paper/lit/CXX.json` (revised claim and reasons, argument notes, gaps,
  counterargument), `argument-nodes/CXX.md`, the highest `lit/review-round*-CXX.json` plus grouped reviews,
  `lit/redteam-CXX.json`, `experiments.md`, `deviations.md`, `scope.md`, `preregistration.json`; lab notes
  `docs/lab/engineering-plan.md`, `production-strategy.md`, `ai-songwriting-agenda.md`; backlog proposals (C08 package
  export, C19 originality screen, C15 bands).
- **Method:** six read-only helpers (P1; P2; P3; P4; P5a = C10-C12; P5b = C13, C14, C19) drafted rows from one brief;
  every cited location was opened by its helper. The lead assembled, normalised and recounted the rows
  (`specs/rp-158-round6-inventory/contracts/check_inventory.py`) and re-checked 40 citations (two per claim; section
  "Citation spot-check"). No builds, provider calls, network use, listening or participant data.
- **Gap types (column e):** `software-missing` (absent, or present only as a library or test function that no CLI, MCP
  or GUI path reaches), `experiment-missing` (the software exists and runs, but the paper has no measurement of it),
  `both`, `none` (covered), `literature-only` (the finding concerns sources, not the system; none were needed).
- **Round 5 (column f):** on `origin/main` (2026-12-03) the engineering ledger shows 4 of 32 Round 5 features passed
  (MG-612, MG-618, MG-623, MG-641). The helpers found code for many others already merged and waiting for a gate
  (marked "in tree", "merged, unrecorded" or "code present, ledger pending"); MG-637, MG-638, MG-639 and MG-642 are on
  branches. Pending features are credited as planned only, from their acceptance text, never as done.
- **CI caveat:** the cross-compiler signal named under C03/C20 (CI builds with VS 2022 on `windows-2022`, local presets
  use VS 2026) exists only for green CI runs. The last green `windows-ci` run on `main` is from 2026-12-01; later runs
  were cancelled or pending at the time of writing.

- **Refresh 2026-12-03 (phase 2 start, `main` at `9f61236b`):** since the pin, `src/` and `include/` changed only in
  7 GUI/Qt files (removal of the `models/` folder). Two citations moved: `src/gui/panels.cpp:864-865` (connectivity
  latency text) is now `:843`, and `:272-282` (quality dashboard unknowns) is now about `:255-262`. All other cited files
  are unchanged. The engineering ledger on `main` still records 4 of 32 Round 5 features as pass; per the owner, about
  75% of Round 5 is implemented (merged, awaiting the gate). Paper-side mismatches (G13 and section B of the hand-over)
  were sent to the research lead.
- **Gate status update 2026-12-03 (`origin/main` at `a3408665`):** the counts above ("4 of 32", "merged, awaiting the
  gate") are superseded. The engineering ledger now records 28 of 32 Round 5 features (MG-612..643) as pass at the
  batch gate on main a3408665, 2026-12-03. Not pass: MG-638, MG-639 and MG-643 (pending) and MG-642 (in progress). In
  column (f), "in tree", "merged, unrecorded", "code present, ledger pending" and "(merged)" now read as pass for every
  MG ID except those four; "no code yet", "branch" and "unmerged" still describe MG-638, MG-639 and MG-642 as of the
  read-only pass. Passing a gate is not an evaluation: rows that say "not evaluated" or "unmeasured" are unchanged, and
  every gap in columns (d) and (e) stands until an experiment measures it.

## Headline findings

1. **No language model appears in any confirmatory experiment.** X1-X7 test the deterministic substrate only. Every
   comparison the red teams ask for that involves an LLM (direct notes vs plan, checked LLM-only route, roles vs one
   agent, tool-grounded diagnosis, repair vs resample, matched Claude vs Qwen) is blocked; several also lack the
   software arm (no single-agent mode, no direct-notes-from-brief path, no seeded-fault diagnosis harness).
2. **Many paper-relevant capabilities are not reachable.** Adherence checks (`promptAdherence`,
   `evaluateStructureAdherence`), the originality screen, metric validity and bootstrap statistics, the critic ablation,
   the critique loop, MAP-Elites search and the durable retry runner are reachable only from tests or the
   `real_validation` tool; CLI `analyze` reports 39 of about 110 metrics; branch promote and merge are GUI-only.
3. **No detector or checker has a measured error rate.** Motif finder false positives, inner-voice misses, screen recall
   and false alarms, validator false-pass and false-reject, near-duplicate thresholds and false refusals of locks and
   stale checks are all unmeasured.
4. **The plan itself has never been ablated.** No plan-vs-flat, THEME-vs-none, REGISTER on/off, section-plan-vs-none,
   shared-bible-vs-independent or role-context ablation exists, although most can run offline at 0 USD.
5. **Some plan fields are declared but not realised or not checked:** TENSION, CADENCE and (before MG-637) ENERGY TO,
   DEVELOPMENT and VARIATION; album palette and harmonic signature; section locks do not cover notes at commit;
   recurrence has no ceiling; an accepted LLM plan's TEMPO/METER replace the brief's without comparison.
6. **Repeatability is one machine, one build.** Compiler versions are not recorded, `reproduce` skips MGL-compiled
   songs, stored LLM plans were never re-realised, and the implicit CI cross-compiler evidence is unreported.
7. **Silent drops and drifts exist on export and parameter paths:** MusicXML bundle drops (tempo and key changes,
   chord durations, doubled pitches), SMF overlap rewriting, `density` truncation, an energy dead zone and fractional
   integer parameters on the CLI.
8. **Telemetry exists but is unused:** stop reasons, cap hits, failure kinds and latency are in code or evidence logs,
   yet no report or experiment uses them; latency is not in the durable audit.
9. **Paper text and code have drifted apart in places** (paper-side fixes for the research lead): C18 says there is no
   album layer (there is); C12-R3 "rate limits only" vs a library 5xx retry; C11 "pinned versions" vs newest-Opus
   auto-selection; C20 "recorded what was sent and received" vs hash-only audit by default (C09 agrees with the code);
   C16 soft tempo ranges vs a hard tolerance in the genre specialist.

## Roll-up

Counts recomputed from the 80 rows below (P5 = C10-C14, C19).

| Pillar | software-missing | experiment-missing | both | none | literature-only |
|---|---|---|---|---|---|
| P1 | 1 | 3 | 12 | 0 | 0 |
| P2 | 3 | 3 | 6 | 0 | 0 |
| P3 | 0 | 5 | 7 | 0 | 0 |
| P4 | 0 | 8 | 8 | 0 | 0 |
| P5 | 3 | 5 | 15 | 1 | 0 |
| **All** | **7** | **24** | **48** | **1** | **0** |

79 of 80 reasons have a gap; 55 need software (alone or with an experiment); 72 need an experiment.

## Cross-cutting gaps

| # | Gap | Claims | Type |
|---|---|---|---|
| G1 | No LLM arm in any confirmatory experiment; RQ01, RQ04, RQ05, RQ11 blocked by spend and missing software arms | C01, C02, C03, C04, C05, C06, C11, C17 | both |
| G2 | Capabilities reachable only from tests or `real_validation` (adherence, screen, validity, critic ablation, critique loop, QD search, retry runner); CLI shows 39 of ~110 metrics; promote/merge GUI-only | C01, C06, C09, C12, C13, C14, C17, C19 | software-missing |
| G3 | No error rates for detectors, checkers and refusals (motif finder, inner voices, screen, validators, near-duplicate threshold, locks and stale check) | C05, C07, C13, C14, C15, C18, C19 | both |
| G4 | No ablation of the plan (flat vs hierarchical, THEME, REGISTER, section plan, shared bible, role context) | C01, C02, C04, C15, C16, C17, C18 | experiment-missing |
| G5 | Repeatability one machine and one build; compiler not recorded; MGL songs not covered by `reproduce`; stored LLM plans never re-realised; CI signal unreported | C03, C09, C19, C20 | both |
| G6 | Plan fields declared but not realised or checked (TENSION, CADENCE, album palette and harmonic signature, recurrence ceiling, section-lock grain, brief vs plan tempo) | C01, C07, C15, C17, C18 | software-missing |
| G7 | Silent drops on export and parameter paths (MusicXML, SMF overlaps, density, energy dead zone, fractional CLI values) | C03, C08, C16 | software-missing |
| G8 | Telemetry unused: stop reasons, cap hits, failure kinds, latency (not in the audit) | C11, C12 | both |
| G9 | Seed variance never reported; fixed composite weights; four different rules for unknown values | C13, C14 | both |
| G10 | Privacy shown in-process only; no canary or traffic capture; tool results bypass redaction; no loopback-bind check | C10 | both |
| G11 | No transition or seam checks on realised notes at section boundaries; no position-in-form cue to engines | C02, C17 | both |
| G12 | Revision loop optimises a self-median diagnostic, not brief constraints; round limits fixed and unmeasured; no repair vs resample comparison | C05, C06, C13 | both |
| G13 | Paper text vs code drift (C18 album layer, C12-R3 retry, C11 pinned models, C20 vs C09 recording, C16 tempo tolerance) | C09, C11, C12, C16, C18, C20 | paper fix (research lead) |

## Candidate Round 6 work (seed themes for RP-159)

These are ideas gathered per claim (full list with falsifying results in each claim block below). Engineering scope,
order and acceptance are decided in RP-159..RP-162 when Round 5 is near done.

| Theme | Examples from the claim blocks | Claims served |
|---|---|---|
| T1 Experiment harness | one preregistered run runner: manifest, pinned binaries, seeds, sha256, attempt logs, null-result reporting | all |
| T2 Research instruments in CLI/MCP | `adherence` (plan vs brief, score vs plan), originality screen with recorded detector and threshold, `analyze --all --seeds N`, per-metric validity record, objective-conflict diagnostic, `plan.replay` | C01, C13, C14, C17, C19, C20 |
| T3 Plan ablation suite (offline) | hierarchical vs flat; THEME/FOLLOW HARMONY vs stripped; REGISTER on/off; section plan vs none; role context vs independent parts | C02, C15, C16, C17, C04 |
| T4 Realiser and agent comparisons (capped) | LLM-MGL vs direct notes vs checked LLM best-of-k; repair vs resample vs self-critique; roles vs single agent at matched budget; seeded-fault diagnosis with and without tools | C01, C02, C03, C04, C05, C06 |
| T5 Detector calibration | planted transforms (transpose, re-rhythm, ornament, inner voice, reharmonise) for motif finder and screen; validator false-pass/false-reject; near-duplicate threshold; all-voices fingerprints | C05, C14, C15, C18, C19 |
| T6 Reproducibility | cross-machine and cross-compiler hashes (CI VS 2022 vs local VS 2026), `/fp` sensitivity, compiler in manifests, `reproduce` for MGL songs, re-realising stored LLM plans, cross-version archives | C03, C09, C19, C20 |
| T7 Plan-field realisation and seams | realise or flag TENSION and CADENCE; recurrence ceilings; boundary-aware lead engines; seam test; development detector | C02, C15, C17 |
| T8 Export fidelity | package-export proposal (list every drop, structure check in bundles), X5b MIDI roundtrip, third-party reader arm | C08 |
| T9 Telemetry and budget | latency and cache fields in the audit, pinned-model option, log mining of stop reasons and cap hits (0 USD), RQ12 mocked fault grid, requested-form completion check | C11, C12 |
| T10 Privacy measurement | canary test through a logging loopback mock, OS packet capture of offline runs, tool-result redaction, loopback-bind warning | C10 |
| T11 Edit-contract measurement | X4b disjoint proposals and false refusals, note-level section locks, declared-scope check, semantic merge check, semantic staleness probe | C04, C07 |
| T12 Selection and metric honesty | X7b Pareto vs composite vs Chebyshev vs weight sweep; unified unknown-value policy; guards on `campaign`; seed-variance study; exploitation probe | C13, C14 |
| T13 Album structure | RQ18 offline (shared bible vs independent vs shuffled order), palette and signature checks, arc-check shuffle baseline, cross-track duplication screen, selectable order profiles | C18 |
| T14 Persistence measurement | X8 kill-and-recover over real histories, CLI promote/merge, data-only renders in archives, second-machine transfer | C09 |

Phase 2 note (owner requirement relayed by the research lead, 2026-12-03): every Round 6 feature brief
section in the single file `prompts.md` will carry eight ready-to-paste prompts, one per Spec Kit skill in order (specify, clarify, plan,
checklist, tasks, analyze, implement, converge), and `ledger-proposal.json` will point each feature at them.

## Citation spot-check

40 citations re-checked by the lead at `089194fa` (two per claim, drawn with seed 158): the file exists, the cited lines
exist and their content supports the row's statement. Result: 40 of 40 ok, 0 mismatches.

| Claim | Citation | Result |
|---|---|---|
| C01 | `src/mgl/lint.cpp:24-34` | ok |
| C01 | `src/evolution/comparative_benchmark.cpp:621` | ok |
| C02 | `src/mgl/compiler.cpp:1-4` | ok |
| C02 | `src/analysis/metric_harmonic.cpp:118-121` | ok |
| C03 | `src/cli/main.cpp:204-235` | ok |
| C03 | `src/qt/llm.cpp:386` | ok |
| C17 | `src/analysis/metric_tension.cpp:117-121` | ok |
| C17 | `src/evolution/melody_guards.cpp:65-77` | ok |
| C15 | `src/generators/genre_profiles.cpp:55-60` | ok |
| C15 | `src/mgl/lint.cpp:218` | ok |
| C16 | `src/generators/math_engines.cpp:47-60` | ok |
| C16 | `src/ai/ai.cpp:343-347` | ok |
| C18 | `src/analysis/diversity.cpp:95-125` | ok |
| C18 | `src/composer/album.cpp:278-284` | ok |
| C04 | `src/gui/ai_song_flow.cpp:361-363` | ok |
| C04 | `src/orchestration/llm_song_plan.cpp:378-397` | ok |
| C05 | `src/cli_ws/ws_cli.cpp:1344` | ok |
| C05 | `src/orchestration/role_tools.cpp:20-29` | ok |
| C06 | `src/orchestration/revision_specialist.cpp:192-199` | ok |
| C06 | `src/orchestration/critique_iteration.cpp:147` | ok |
| C07 | `src/orchestration/state.cpp:333-370` | ok |
| C07 | `src/workspace/commands.cpp:144-154` | ok |
| C08 | `src/cli/main.cpp:86-94` | ok |
| C08 | `src/cli/mgl_cli.cpp:51` | ok |
| C09 | `src/workspace/selective_merge.cpp:244` | ok |
| C09 | `src/workspace/commands.cpp:155-160` | ok |
| C20 | `src/core/random.cpp:69-74` | ok |
| C20 | `include/midigenesis/core/random.h:1-40` | ok |
| C10 | `src/workspace/transcripts.cpp:64` | ok |
| C10 | `src/ai/privacy.cpp:210-248` | ok |
| C11 | `src/ai/resilience.cpp:140-158` | ok |
| C11 | `include/midigenesis/ai/provider.h:20-33` | ok |
| C12 | `src/ai/budget.cpp:98` | ok |
| C12 | `src/ai/resilience.cpp:140-158` | ok |
| C13 | `src/mcp/evolution_tools.cpp:963-966` | ok |
| C13 | `src/evolution/campaign.cpp:160-164` | ok |
| C14 | `src/mcp/evolution_tools.cpp:646` | ok |
| C14 | `tests/unit/test_diversity_search.cpp:199` | ok |
| C19 | `src/export/package.cpp:47-50` | ok |
| C19 | `include/midigenesis/analysis/analysis.h:84-86` | ok |

SC-005 cross-check (lead, scripted, reason by reason): the red-team files hold 72 reasons with a verdict other than
"stands" across the 20 claims. After the convergence pass, each of the 72 is reflected in its own reason row's column
(d) (citing the red-team file) or in the claim-level gaps (72 of 72; six rows were completed in that pass: C01-R4,
C03-R3, C05-R2, C13-R3, C18-R1, C19-R1).

# Claim-by-claim inventory

## Pillar P1 - Plan, then realise (C01, C02, C03, C17)

Helper notes (read-only pass at 089194fa):

> Read-only pass over worktree `research-round6-plan-582249` (HEAD 089194fa). Every `path:line` below was opened and read.
> Round 5 status note: the ledger lists MG-613..617, 619..622, 624..640, 642, 643 as `pending`, but the code of most of
> them is already in this tree (merged, waiting for a gate): MG-614..636 have `MG-6xx` markers in `src/`. MG-637
> (`feat/mg-637-directives`), MG-638, MG-639 and MG-642 are on unmerged branches; MG-642 also needs the owner's spend cap.
> In column (f), "in tree" means the code is present but not yet recorded as pass.
> Update 2026-12-03 (`origin/main` a3408665): of the features named here, all except MG-638, MG-639, MG-642 and
> MG-643 are now pass at the batch gate on main a3408665, 2026-12-03 (see the gate status update at the top).

### C01 - Plan, then compile
**Revised claim (paper):** For general LLMs without music training, an explicit typed plan that is realised
deterministically should meet explicit musical constraints better than writing notes directly, which fails more often
as constraints stack. The comparative evidence is two preprints whose mechanisms are not isolated, the compiler is
untested, and checking or verifier training can raise adherence without a plan.
**Pillar:** P1

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Untrained LLMs miss stacked explicit constraints. Structured pipelines beat direct LLM writing in two preprints. X2 (offline prose vs structured) was a ceiling tie, and the genre result (24/24 vs 6/24) is post hoc. | Offline prose arm: unmatched genre falls back silently to `progressive_trance` (`src/ai/ai.cpp:357`). LLM plan path: the reply's MGL is checked (`src/orchestration/llm_song_plan.cpp:356-430`). The only path where an LLM writes notes is the MG-375 study: roles write notes in windows over an offline reference (`src/orchestration/full_song_workflow.cpp:287`, `studyWindows` at :84), which does not take a brief. MG-286 real arms use the LLM to write MGL directly (`src/evolution/comparative_benchmark.cpp:621,637`); none writes notes from a brief. MGL can carry explicit notes (`src/mgl/patch.cpp:1`, MG-155). | No arm of the product or the harness has an LLM write notes directly from the same brief, so plan vs direct on the same briefs (RQ01) cannot run. X2 has no LLM. | "Direct-notation LLM vs MGL+engines (RQ01)" is blocked (`preregistration.json` blocked_arms[0]). Red team: "if verifier-trained direct generation reaches 0.797 without a plan layer, what does the plan layer add" (`lit/redteam-C01.json` reasons[0].must_answer). Also untested: a checked direct-notes arm, i.e. the same verifiers applied without a plan. | both | MG-634 (in tree) only removes the silent genre fallback of the offline arm. MG-642 is one real song with no comparison arm. Otherwise - |
| R2 | A typed, parse-checked plan makes malformed output detectable. MidiGenesis validates after generation (it does not constrain decoding) and removes errors only by refusal or repair. The baseline malformed rate is about 5% for frontier models. | The plan request has no output schema or grammar: free text, from which MGL is extracted (`llm_song_plan.cpp:280-305`, extractor `extractMgl` :324-351). JSON-schema decoding exists only for other structured calls (`src/qt/llm.cpp:241-242`, `src/qt/claude.cpp:83`). Checks run after the reply: parse/semantic checks plus MG-619 lint (`llm_song_plan.cpp:372-400`; rules in `src/mgl/lint.cpp:24-34`). There is one repair turn (`include/midigenesis/orchestration/llm_song_plan.h:59` `kMaxLlmPlanRepairTurns = 1`; `llm_song_plan.cpp:525-552`). Attempts and repair turns are recorded per plan (`llm_song_plan.cpp:502-503`). | Detection exists. Malformed, refusal and repair rates are recorded per attempt but never aggregated. There is no prevention path (no MGL grammar at decoding time). Legal but degenerate plans pass unless lint encodes the fault. | Malformed or inadmissible rate per provider is unmeasured (only P1a: Qwen 2/4 refused, `experiments.md` sec 4). The red team asks for the "post-hoc-validation vs decoding-time distinction" and an answer to legal-but-degenerate output (`lit/redteam-C01.json` reasons[1].must_answer). Untested: whether strict formats cost quality (Tam et al., in the C01 argument_note). | both | MG-619 lint (in tree), MG-625 full messages in the repair turn (in tree) and MG-624 keeping the refused MGL (`llm_song_plan.cpp:549,578`, in tree) make the rate measurable but do not measure it. |
| R3 | Rescoped in round 5: the plan is the step where a prose brief becomes explicit, checkable targets. The step is lossy (Text2Score: planner quality governs delivered key match). | The brief's prose tempo and metre are parsed (`src/composer/brief.cpp:284-300`, fix 115ed397). When a plan is accepted, the plan's first TEMPO and METER replace the brief's values without any comparison (`llm_song_plan.cpp:414-421`). The key is kept only if the brief set it (`:413`). The draft check tests ranges only, not agreement with the brief (`src/orchestration/plan_editing.cpp:291-331`). The person then reviews the plan card (`src/composer/ai_song_flow.cpp:92-110`). | Nothing scores the LLM-written plan against the brief, so a P1a-type drift (plan tempo overriding the brief) is accepted silently whenever a brief value is overwritten. The step the reason names is not measured in the system. | "No study scores an LLM's music plan directly against the brief" (`lit/C01.json` reasons[2].argument_note). R3/R4 "have had no blind red team" (`argument-nodes/C01.md` open items; `lit/review-round5-C01.json` redteam_needed). Plan-vs-brief agreement rate per provider is unmeasured. | both | - (MG-628 defines a plan-quality A/B, not plan-vs-brief conformance) |
| R4 | Learned realisers miss key and chords. A compiler that realises key, metre, tempo and chords deterministically is designed to remove that gap. This is unproven: X2 is a tie with no LLM. | Tempo, metre and key are set from the plan (`src/mgl/compiler.cpp:680-682`, projection). Chords and key go into every engine's context (`compiler.cpp:319-321`). Note-level chord fit is left to each engine and is measured afterwards (`src/analysis/metric_registry.cpp:64` chord_tone_ratio; `src/analysis/metric_song.cpp:278-290` guards). The adherence check compares the declared key with itself (`src/analysis/analysis.cpp:567-570`). The realised key is only a soft estimate (`src/analysis/structure_adherence.cpp:166,177`). `promptAdherence` and `evaluateStructureAdherence` are called only from test tools (`tests/tools/hybrid_run_lib.cpp:172-178`, `tests/tools/metric_tool.cpp:276`), not from the CLI, MCP or GUI. | Tempo and metre hold by construction. Chords do not: they hold only for FOLLOW HARMONY themes or snapped engines. Key adherence checks are circular, because they check the declared field. No same-brief comparison with a learned realiser exists. | "No study compares a deterministic compiler with a learned realiser on the same brief" (`lit/C01.json` reasons[3].no_direct_search). X2 "tie at ceiling with no LLM" (`experiments.md` X2). The rate at which the realised notes fit the plan's key and chords, per field, is unmeasured. Extractor error is unmeasured. Red team (`redteam-C01.json` reasons[3], drop): regional regeneration may break form at the edit; preservation outside the span and seam quality at regenerated regions are unmeasured. | both | MG-620 FOLLOW HARMONY (pop hook 0.486 to 1.000) and MG-621 chord snap (lab songs 0.941), both in tree, partly close the chord-field gap. Neither measures it per field against a learned realiser. |

**Claim-level gaps:**
- Red-team counterargument: checking plus training gives adherence without a plan. The node concedes this, and the
  check-without-plan arm (the same MG verifiers applied to direct LLM notes) is never run.
- RQ01 is blocked (provider cap). The MG-375 direct-notes path is a windowed study over a fixed reference, not a
  brief-driven arm (`baseline.md` row C01).
- Two structure checks exist only in test harnesses: `promptAdherence` (`analysis.cpp:562`) and
  `evaluateStructureAdherence` (`structure_adherence.cpp:76`). A user or agent cannot ask "does this song meet its
  plan or brief?"
- The open item that R3 and R4 need a blind red team is unresolved (RP-118 should not close).

**Candidate Round 6 work (ideas only):**
- software: product `adherence` command and MCP tool (plan vs brief, score vs plan, per field, realised-key estimate as
  a hard option). Falsified if realised chord or key fit stays at about 0.5 on any engine while the declared field passes.
- experiment: matched three-arm offline-plus-capped run on 24 briefs: (A) LLM writes MGL then compile; (B) LLM writes
  notes directly as MGL NOTE patches; (C) B plus the same lint and verifiers with best-of-k at matched calls. Falsified
  if A does not beat C on stacked-constraint satisfaction.
- experiment: prose-to-targets fidelity. Paraphrased briefs (not the X2 template), score the LLM plan's fields against
  the brief before compiling. Falsified if plan-field agreement is at least the offline parser's.
- experiment: malformed and refusal rate per provider from stored attempts (MG-624 drafts), compared with the 5%
  frontier baseline. Falsified if the repair turn recovers fewer than half of the failures.

---

### C02 - Hierarchical plans for long-form structure
**Revised claim (paper):** In trained symbolic generators, an explicit upper layer (lead sheet, structure graph or
given form, given motifs, boundary positions) goes with better measured or rated structure and control than flat
generation, in a few unreplicated studies with unvalidated measures. No study tests LLM-written form plans. External
checks help mainly as acceptance tests for the rules they encode.
**Pillar:** P1

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | A whole-song upper layer goes with better structure scores and ratings in trained generators. Nothing is shown for LLM-written form plans, and the node says no X experiment compares plan-driven with flat generation. | MGL is hierarchical: semantic, then timeline, sections, harmony, motifs, then per-cell engines (`src/mgl/compiler.cpp:1-4`). LLM plans without SECTION are refused (`llm_song_plan.cpp:407-409`). Structure measures exist: `form.boundary_novelty` (`src/analysis/metric_form.cpp:127-130`) and `longform.form_balance` (`metric_registry.cpp:151`). | No flat or no-form arm exists in the plan path. A flat arm could be emulated offline with a single-SECTION MGL plan, but it has never been run. The structure indicators are not validated against perception. | "Experiments that would answer the red team: plan-driven vs flat generation with a listening guard" (`argument-nodes/C02.md` open items). Must answer: why gains for learned lead-sheet layers "transfer to LLM-written form plans compiled by deterministic engines" (`lit/redteam-C02.json` reasons[0].must_answer). | experiment-missing | - |
| R2 | Given motifs make recurrence controllable and countable by construction. Perceived development is barely tested, and LLMs sometimes copy given motifs. | THEMEs become project motifs with tagged notes (`compiler.cpp:201-213`, MG-615). Recurrence metric: `longform.theme_recurrence` (`metric_registry.cpp:139`) and hook metrics (`metric_song.cpp:266-277`). In this tree DEVELOPMENT and VARIATION are recorded, not realised (`compiler.cpp:136,142,148-150`; `src/mgl/coverage.cpp:99,134`). | Recurrence holds by construction (X6: motif_recurrence fell in 24/24 shuffles). Development cannot be produced yet. There is no check that tells development apart from verbatim looping. | Red team: "what evidence shows that named development operations produce perceived thematic development rather than countable recurrence" (`lit/redteam-C02.json` reasons[1].must_answer). Automatic motif measures agree poorly with annotators (Ren et al., C02 R2 argument_note); the agreement of MG motif metrics is unmeasured. | both | MG-615 and MG-623 (in tree) make recurrence countable. MG-637 (branch, unmerged) realises DEVELOPMENT on theme statements. No development measure. |
| R3 | Real boundaries carry long notes and, in pop, cadential harmony. An explicit boundary timeline restored the closing tonic and long notes in one study. | Cadence goals are "validated, not generated" (`compiler.cpp:157-158`; `coverage.cpp:70,149-153`, `mgl.harm.cadence_mismatch` on the plan's chords). Boundary metrics read the plan's chord map (`metric_registry.cpp:70` cadence_strength; `src/analysis/metric_harmonic.cpp:118-121` cadence_coverage). One realised-melody measure exists: `expressive.phrase_end_lengthening` (`src/analysis/metric_expressive.cpp:68-71`). | No engine is told where section or phrase ends fall in order to place a closing tonic or long note. The cadence checks test the plan's chords, not the realised melody. Nothing checks melodic tonic or long notes at the declared section ends. | Must answer: "replication with another generator or corpus, and does the effect hold beyond pop" (`lit/redteam-C02.json` reasons[2].must_answer). Unmeasured: how often MG output marks declared boundaries with a long note or melodic tonic. | both | MG-621 (in tree) fixes `search_cadence_target` in 3/4 only. MG-637 (branch) gives CADENCE only a no-effect warning. |
| R4 | A sound validator with retries raises the share of plans that meet its rules. Much of that gain is acceptance plus retries. Frontier self-checks also cut errors. | Lint errors are fed back in the single repair turn (`llm_song_plan.cpp:378-400,525-534`; `llm_song_plan.h:59`). Lint covers ranges, register minimums, band overlap, theme loop, bar sums, strong-beat chord tones, names and channels (`src/mgl/lint.cpp:24-34`). | Only one repair turn. There is no self-critique arm, no resampling arm and no budget accounting by arm. Lint has no rule for form, recurrence bounds, boundary or brief conformance. | "Does validator feedback beat budget-matched resampling with the same validator, and which plan omissions fall outside what the lint encodes?" (`lit/redteam-C02.json` reasons[3].must_answer). The node lists "validator feedback vs budget-matched resampling ... in music" as needed. | both | MG-619 and MG-625 (in tree) supply the validator and the feedback. MG-633 campaigns (in tree) could host the arms. No comparison is defined. |

**Claim-level gaps:**
- No LLM-written form plan has been compared with anything, and the claim says so.
- X6 is by construction and not C02 evidence. No X experiment measures quality or compares plan with flat generation
  (`argument-nodes/C02.md` Experiments).
- Engine content must also respond to position (Dai, Yu and Dannenberg 2022). Engines receive section bars and energy
  but no position-in-form cue, and this is unchecked for a plan-plus-engines system (C02 R1 argument_note).

**Candidate Round 6 work (ideas only):**
- experiment: hierarchical vs flat offline. The same 24 briefs, compiled once as the full MGL plan and once collapsed
  to one SECTION with the same tracks and engines. Score form.boundary_novelty, theme recurrence and hook metrics.
  Falsified if the flat arm scores within the seed-to-seed spread.
- experiment: validator feedback vs resampling. Capped LLM plans, same lint, same call budget k: (a) repair with lint
  text, (b) blind resample, (c) self-critique. Falsified if (a) does not beat (b) on lint-clean rate.
- software: boundary realisation. Pass section-end and phrase-end positions to lead engines (optional closing
  tonic or long note) and add a realised-melody boundary check. Falsified if the boundary-marking rate does not rise
  over the unmodified engine.
- software and experiment: development detector (transformed recurrence of a theme by transposition, inversion or
  fragmentation, vs verbatim). Measure it on MG-637 DEVELOPMENT output. Falsified if the detector cannot tell
  DEVELOPMENT output from looped output.

---

### C03 - Training-free realisers of an LLM's plan
**Revised claim (paper):** Training-free procedural generators can serve as checkable realisers of an LLM plan:
written constraints hold (at a hand-encoding cost), a few parameters shift output as intended in small studies, and
output reproduces from a recorded plan and seed (X1). A trained realiser beat an LLM-only pipeline (Text2Score).
Complementarity of training-free realisers with LLMs is untested; the round-6 review says it was "tested once,
weakly" (M6(GPT)3).
**Pillar:** P1

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Rules written into an engine hold by construction, at a knowledge-engineering cost. Compliance is not quality. | Register bounds go to engines (`compiler.cpp:350-353`). Notes outside a section are dropped and announced (`compiler.cpp:385-386,464-465`). The hard gate checks roles, length, ranges and locks (`src/analysis/analysis.cpp:81-110`; range reasons at :24). | The constraints that hold are structural (register, section span, locks). The cost of hand-encoding them is never accounted for. Lint (MG-619) is still post hoc, not by construction. | Must answer: "Why choose hand-encoded rules over constraint-enforcing learned generators ... how is the knowledge-engineering cost ... accounted for?" (`lit/redteam-C03.json` reasons[0].must_answer). Unmeasured: share of output constraints guaranteed by construction vs by checks. | experiment-missing | MG-618 (pass): the gate honours REGISTER and PROGRAM. MG-636 (in tree): announced engine fallback. Partial. |
| R2 | For a few parameters, settings move output in the intended direction under tested configurations. Parameters interact. X3: `density` tracks its level (after truncation), `energy` is weak and thresholded. | `density` is still read as an integer by truncation (`src/generators/catalog.cpp:181-182,247`; deliberately not marked integer, so 2.5 is read as 2). Drum `energy` acts through thresholds (`src/generators/rhythm_arrangement.cpp:112-131`: >0.5, >0.6, >0.8). The compiler passes section ENERGY only to engines with an `energy` parameter (`compiler.cpp:360-362`). ENERGY TO is not realised in this tree (`compiler.cpp:152-154`). | X3's two defects remain in the code: silent fractional truncation and the dead 0-0.5 energy zone. Interaction between parameters is untested. | Must answer: how R2 "addresses parameter interaction ... and why is procedural control preferable to learned control" (`lit/redteam-C03.json` reasons[1].must_answer). Untested: parameter interaction (density by energy by register) and graded form or length control. | both | MG-621 (in tree) adds a DENSITY sustain mode but keeps `density` fractional-tolerant. MG-637 (branch): ENERGY TO velocity ramp. The truncation and threshold issues stay open. |
| R3 | Written constraints can be checked mechanically, and zero-shot LLMs miss stacked ones. The same checks can rerank or train LLMs, so checkability belongs to constraints, not engines. | Full registry through MCP `evaluate.metrics` (`src/mcp/evaluation_tools.cpp:561,623`; `computeSymbolicMetrics` `src/analysis/calibration.cpp:220-230`). CLI `analyze` gives the 39 base metrics plus the song family only (`src/cli/main.cpp:204-235`). Song guards are in `metric_song.cpp:278-311` (MG-623). | Checks exist and are reachable, but the CLI still does not expose the whole registry (X6 missed `interval.gap_fill`, deviations item 5). There is no arm in which the same checks rerank an LLM's direct output. | Untested: "training-free realiser vs checked LLM" at matched samples. The round-6 review notes untrained Qwen3-8B reranking matched a trained policy at 32-64 samples (`lit/review-round6-C03.json` fixes_needed, node_review). Red team (`redteam-C03.json` reasons[2], concede): complementarity of procedural and LLM families is unmeasured; no hybrid-vs-single-family comparison exists. | both | MG-622 guards and MG-623 song metrics (pass): more checks. No arm. |
| R4 | The engine reproduces from a recorded plan, seed and build (X1: 72/72 and 60/60, one machine). The hosted LLM stage is not reproducible by seed. | Seeded per-cell substreams (`compiler.cpp:318,363`). Seed and source hash are written to metadata (`compiler.cpp:578-581`). The LLM plan is stored with request digests, reply hash and brief hash (`llm_song_plan.cpp:494-509`). Claude is sent no temperature (`src/qt/claude.cpp:86`). Local LLM temperature defaults to 0.7 (`src/qt/llm.cpp:386`). Pinned compiled MIDI sha256 is checked for corpus songs (`tests/unit/test_mgl_corpus.cpp:102,291`); CI runs that check on a hosted runner with the VS2022 preset (`.github/workflows/windows-ci.yml:61-65`). | Reproducibility from the recorded plan onward is real, and the plan is archived. Cross-machine and cross-compiler identity is implicitly exercised by the CI hash pins but never reported (X1 says one machine). There is no replay command that recompiles a stored AI plan and checks it against the stored score hash. | Must answer: "How does the paper reproduce or archive the LLM plan stage ... and what evidence ... supports seed variance mattering for a procedural engine?" (`lit/redteam-C03.json` reasons[3].must_answer). Cross-machine hashes are unreported (`experiments.md` X1 scope). Plan-stage run-to-run variation per provider is unmeasured. | both | MG-624 (in tree) stores refused plans too. No Round 5 feature covers cross-machine identity or plan replay. |

**Claim-level gaps:**
- The comparison against fine-tuned symbolic LLMs or checked LLM-only pipelines is untested (red-team verdict
  "narrow"). The round-6 review asks to reword "untested" to "tested once, weakly" because of M6(GPT)3.
- The measured gains in the literature come with training (ChatMusician, MIDI-LLM, Text2Score). There is no MG arm in
  which a training-free realiser and a checked LLM-only route meet on the same briefs.
- Below the level of professional composers: no claim, no measure (scope excludes quality).

**Candidate Round 6 work (ideas only):**
- experiment: cross-machine and cross-compiler determinism. Recompile the 20 lab MGL fixtures and 24 briefs on the CI
  runner (VS2022) and locally (VS2026). Record byte and canonical identity. Falsified if any canonical note event differs.
- software: `mgl replay` / MCP `plan.replay`. Recompile a stored plan (from its digest record) and compare it with the
  stored score hash. Falsified if a stored AI song does not reproduce.
- software: mark `density` integer (or quantise with a warning) and remove the energy dead zone (continuous
  thresholds). Then rerun X3 with an interaction grid (density by energy). Falsified if monotonicity breaks under
  interaction.
- experiment: training-free realiser vs checked LLM-only at matched samples (capped): the same plan, (a) MG engines,
  (b) the LLM writes the notes for that plan, reranked by the same MG checks at k = 8 and 32. Falsified if (b) at k = 32
  matches (a) on constraint satisfaction.

---

### C17 - Section plans and full-song structure
**Revised claim (paper):** Section plans state full-song targets (bounded recurrence, boundary conventions,
per-section length and tonal tension) that can be checked outside the generator. Architectures and representations
can also supply long-range recurrence. Whether LLM-authored section plans improve brief adherence or the music is
untested (TOMI gave every arm the same section sequence; M6(GPT)3 has no plan ablation). Metrics that mirror the plan
are partly satisfied by the schema itself.
**Pillar:** P1

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Distant sections need a coordinating mechanism. A plan is one, chosen because it states checkable targets, not because it is shown superior. Reuse links (TOMI) carried the gain. | Section plan plus THEME reuse across sections, with per-section `IN <SECTION> { THEME }` overrides (`compiler.cpp:172-178`, MG-617) and tagged motifs (`compiler.cpp:201-213`, MG-615). The LLM must emit SECTIONs (`llm_song_plan.cpp:407-409`). | MG already has the "reuse links" mechanism (THEME), but plan and reuse are never separated, and there is no unplanned LLM arm. | "No study compares an LLM-authored or explicit full-song section plan with an unplanned arm" (`lit/C17.json` reasons[0].no_direct_search). Must answer: Museformer and TOMI (`lit/redteam-C17.json` reasons[0].must_answer). Untested: plan only vs plan plus THEME reuse vs neither. | experiment-missing | MG-615 and MG-617 (in tree) make reuse measurable. No ablation. |
| R2 | Recurrence is pervasive and measurable. Excess repetition is a risk, so a recurrence target should carry an upper as well as a lower bound (design caution). | `longform.theme_recurrence` band 0.4-1.0 (`metric_registry.cpp:139`) and `song.hook_recurrence` band 0.6-1.0 (`metric_song.cpp:266-272`): both are open at the top. `longform.repetition_balance` has a 0.3-0.8 band but is a descriptor (`metric_registry.cpp:143-144`). MG-622 guards have floors and ceilings for entropy, stepwise motion and range, but none for recurrence (`src/evolution/melody_guards.cpp:65-77`). | The upper bound the reason promises is not implemented. Search or refine could raise exact recurrence without any alarm. | Must answer: "what stops a recurrence target from rewarding [excess repetition]?" (`lit/redteam-C17.json` reasons[1].must_answer). Unmeasured: how often evolve or LLM revision drives hook or theme recurrence to 1.0. | software-missing | MG-623 (pass) adds hook metrics without a ceiling. MG-622 (in tree) has no recurrence guard. Not closed. |
| R3 | A plan can state boundary conventions that a check can test. This measures conformance, not transition quality. Two-sided infilling only at phrase scale. | Boundary checks read the plan's chord map (`metric_registry.cpp:70`; `metric_harmonic.cpp:118-121`). `longform.transition_smoothness` measures only density jumps (`metric_registry.cpp:146`). `form.boundary_novelty` (`metric_form.cpp:127-130`). MCP `arrangement.transition` generates a one-sided fill toward the next key with a fixed seed (`src/mcp/arrangement_tools.cpp:279-315`). There is no two-sided seam generation and no seam test. | Conformance checks mostly mirror the plan (chords are the plan's). Seam quality and two-sided conditioning are absent. | Must answer: "why is a passed seam check evidence of a good seam rather than of conformance to the plan's own declaration?" (`lit/redteam-C17.json` reasons[2].must_answer). Untested: transition/seam tests (realised-melody continuity across section boundaries vs within-section). | both | - (MG-637 on its branch only warns that CADENCE has no effect) |
| R4 | Tonal tension and length can be separate score-level fields. Tonal tension is not energy (loudness dominates perceived tension), and learned controls leak into density. | Section TENSION is stored (`coverage.cpp:61`) and lost in the song-request projection (`compiler.cpp:689`). No generator reads it on the MGL path: grep finds only `rhythm_arrangement.cpp:602`, which derives tension from energy. TENSION is measured by `tension.curve_correlation` (`src/analysis/metric_tension.cpp:117-121`). ENERGY reaches only engines with an `energy` parameter (`compiler.cpp:360-362`). Energy fit is checked by `song.energy_curve_fit`, which combines density, velocity and active tracks (`metric_song.cpp:311-317`); `longform.energy_arc_fit` uses density only (`metric_registry.cpp:136`). Section length is enforced (`structure_adherence.cpp:129`). | Length is realised. The TENSION field is checkable but never realised, so its curve correlation measures accident, not control. Leakage of ENERGY into tension or pitch is untested. | Must answer: "TenseMusic: loudness ... carried the largest weight ... why call a tonal-tension field an energy target?" (`lit/redteam-C17.json` reasons[3].must_answer). Untested: separability in MG (vary TENSION holding ENERGY and vice versa, measure cross-effects). | both | MG-623 energy_curve_fit (pass) and MG-637 ENERGY TO (branch) cover energy. TENSION realisation: - |

**Claim-level gaps:**
- No experiment tests plans (node: "none tests plans"). Plan vs no plan on brief adherence is the claim's own "untested".
- Circularity: plan-shaped metrics (cadence strength, energy arc fit, theme recurrence) are partly satisfied by the
  schema. No non-plan-derived structure measure is paired with them.
- RQ17 (brief adherence) only ran offline on template prose (X2 ceiling). Duration was scored only in the prose arm.

**Candidate Round 6 work (ideas only):**
- software: recurrence ceiling. Upper-band alarms for `longform.theme_recurrence` and `song.hook_recurrence` in the
  MG-622 guard table and in evolve ranking. Falsified if evolve winners still reach 1.0 recurrence without an alarm.
- software: realise section TENSION (harmony choice or voicing distance from the tonic per section) or mark it as
  having no effect. Then run a 2x2 separability grid (TENSION by ENERGY). Falsified if the tension proxy moves with
  ENERGY as much as with TENSION.
- experiment: section-plan ablation offline, then capped. (a) Full plan with THEME reuse, (b) plan without reuse
  (themes replaced by per-section engines), (c) no form (one section, same length). Score schema-independent measures
  (boundary novelty, SSM-based repetition). Falsified if (b) does not differ from (c).
- software and experiment: seam test. Realised-melody continuity across section boundaries vs within-section
  bars (interval size, register jump, rhythmic gap), reported per boundary. Falsified if boundary seams are no worse
  than within-section bars in default output (in that case the check has nothing to repair).

## Pillar P2 - Musical control surfaces (C15, C16, C18)

Helper notes (read-only pass at 089194fa):

> Read-only inventory at worktree HEAD 089194fa. Paths relative to the repo root. Code facts below were read at HEAD.
> Important cross-cutting fact: several Round 5 features already have code on this branch's ancestry while their ledger
> records are still `pending` (MG-615, 617, 619, 620, 621, 622, 629, 630, 635, 637 tags appear in src/; MG-638 does not).
> Column (f) marks these "code present, ledger pending" where it matters.

### C15 - Harmony and motif plans make melody-structure measures checkable
**Revised claim (paper):** Explicit harmony and motif/theme plans make chord-tone ratio, planned-theme recurrence and
phrase repetition controllable and checkable against human-referenced, per-style bands; they are guards, not quality
scores. Per-part ranges make separation and crossing checkable (one segregation cue); no evidence ranges reduce collisions.
MidiGenesis bands are self-calibrated on engine output.
**Pillar:** P2

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **chord-relative measures.** Chord context defines chord-tone/consonance ratios that can be computed and steered; check against human-referenced bands per style, not maximise. | `harmony.chord_tone_ratio` = on-beat notes of all pitched tracks vs sounding chord (src/analysis/analysis.cpp:259-270). Pop band 0.81-0.97 from engine seeds 1..8, "not a quality target" (src/generators/genre_profiles.cpp:55-60). Steering exists: FOLLOW HARMONY snap (src/mgl/compiler.cpp:451-452), engine `chord_snap` (src/generators/catalog.cpp:259-269). | No human-corpus band; the metric (all parts, on-beat) matches no human reference (Choi = melody at onset; NCT = all voices all onsets). Steering pushes toward high fit, the regime DeepChoir found non-monotone. | Human-referenced band never computed with the same measure (review-round5-C15 code_fact_checks[5]; redteam-C15 reasons[0].must_answer "What target band ... and from which corpus?"); no dose-response of snap strength vs any guard. | both | MG-620/621 (code present, ledger pending) add steering, targets >= 0.85-0.9: makes the claim's "controllable" half real but widens the band gap; MG-622 partial (melody bands, not chord-tone). |
| R2 | **planned theme recurrence.** Motif/theme conditioning yields recurrence verifiable against the known plan; transformed-occurrence counts must carry detection error. | `longform.theme_recurrence`: plan tags, presence per section, one tagged note suffices (analysis.cpp:477-497). `song.hook_recurrence`: exact interval match of first-chorus hook (src/analysis/metric_song.cpp:266-272). Plan-free `melody.motif_recurrence` = exact interval 4-grams (analysis.cpp:344-347). | Tag presence does not verify realised intervals; no detector for varied/ornamented occurrences; no detection error reported anywhere. | Detection error / false-positive rate of exact and transformed occurrence matching (redteam-C15 reasons[1].must_answer, Wang 2025 F1 0.372); plan ablation (same brief with vs without THEME) never run (node: "No experiment varies a plan"). | both | MG-615 (code present) makes tags measurable for MGL THEMEs; MG-623 hook metrics (recorded). Neither reports error. |
| R3 | **phrase repetition.** Repetition is measurable; generators differ; realised structure must be measured with measures that separate form from loops; meeting a target is not merit. | `form.motif_recurrence`: bars with SSM Jaccard >= 0.75 (src/analysis/metric_form.cpp:124-126); development.* descriptors (novelty, repetition balance) exist in metric_development.cpp; reachable via MCP `evaluate_metrics` (src/analysis/calibration.cpp:220-230, src/mcp/evaluation_tools.cpp:269) but CLI `analyze` reports only the 39 base metrics (src/cli/main.cpp:208). | No metric labelled as loop-vs-form discriminator; no validation that any repetition metric separates looped from formally repeated material. | Loop-vs-form construct test (redteam-C15 reasons[2], Li et al. over-repetition); "with-plan vs no-plan" repetition comparison (Yin: learned model matched template). | both | - |
| R4 | **ranges, separation, crossing.** Ranges are enforceable; separation and crossing are score-computable cues partly predicting segregation; no evidence ranges reduce collisions. | REGISTER overrides engine range (src/mgl/compiler.cpp:350-353); hard gate range errors (analysis.cpp:24-57, 93-94); `arrangement.register_collisions` within 2 semitones (analysis.cpp:426-439); `voice.crossing_rate` (src/analysis/metric_voice.cpp:153); crossing style bands from literature conventions (src/analysis/metric_style.cpp:23-25); range lint (src/mgl/lint.cpp:218). | Enforcement and measurement exist; whether REGISTER layouts lower collisions or crossings has never been measured. | Range-on vs range-off collision/crossing comparison (no_direct_search C15-R4; redteam-C15 reasons[3] "how much segregation can range constraints secure?"); single-timbre segregation unmeasurable here (no listeners). | experiment-missing (software for a planner missing) | MG-638 (no code yet) acceptance "lowers register collisions on the lab songs" would give the first in-product test; MG-619 lint (code present) partial. |

**Claim-level gaps:**
- RQ15 has no experiment at all; X6 only shows chord-tone and motif recurrence drop under pitch shuffle (construct check),
  X7 only touches chord-tone ratio. "No experiment varies a plan" (node C15).
- Red-team "what would change": human-referenced per-style bands computed with MidiGenesis's own measure on a lawful
  human corpus; without them a check only confirms plan execution (redteam-C15 strongest_counterargument).
- Non-monotonicity (DeepChoir) is conceded but untested in MidiGenesis: no guard has an upper "too much" alarm for
  chord-tone fit (MG-622 adds a stepwise ceiling only).

**Candidate Round 6 work (ideas only):**
- experiment: plan ablation - same 24 briefs compiled with THEME/FOLLOW HARMONY vs plan stripped; falsified if
  theme_recurrence/chord-tone shift is within seed noise.
- software: `analyze --band-source` that computes chord_tone_ratio/hook metrics on a user-supplied lawful MIDI folder
  and stores the resulting band with provenance (human-referenced bands, no corpus shipped); experiment: compute them on a
  public-domain/open-licence corpus; falsified if engine bands sit inside human bands for every style (then the
  self-calibration concern is moot).
- experiment: detector error for exact occurrence matching - plant transformed/ornamented copies of known motifs in
  fixtures and in independent tracks; report recall and false-positive rate; falsified if FPR on independent tracks > 5%.
- experiment: REGISTER layout on vs off (role defaults) over the lab songs; falsified if register_collisions and
  crossing_rate do not drop.
- software: expose the full symbolic metric set on CLI `analyze` (currently 39 of ~110) so experiments need no MCP.

---

### C16 - Explicit rhythm and expression parameters are settable and measurable
**Revised claim (paper):** Timing, density and velocity parameters make these attributes settable and measurable (true by
construction in a deterministic engine); in learned generators metre and shared-context conditioning change timing
regularity and cross-part relations, not reliably toward human values. Velocity is set through MGL notes, PATCH VELOCITY
and song-level energy scaling, not a strategy parameter. Targets are soft, style/tempo-relative fidelity ranges.
**Pillar:** P2

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **metre information and timing.** Metre information changes timing statistics in learned models; MidiGenesis constrains timing by construction; targets checked against human ranges. | Engines write onsets on the grid; `density` is an integer param on 6 contour engines (X3). Integer-value check exists (src/generators/math_engines.cpp:47-60) but is called from MCP (src/mcp/generator_tools.cpp:97); registry run checks range only (math_engines.cpp:102-106) and CLI `preview` parses `--param` with stod (src/cli/main.cpp:568-575), so fractional levels still reach engines on CLI. | X3 needed a post hoc fix for silent truncation; finer-than-integer control is impossible; no human timing reference range for engine output. | Adherence the renderer does not guarantee (redteam-C16 strongest_counterargument); whether `density` is fine-grained (experiments.md X3: "test does not establish..."). | software-missing (partly) | MG-621 (code present, ledger pending) refuses fractional ints on MCP; CLI preview path appears unfixed - verify. |
| R2 | **cross-part relations.** Cross-part metrics are measurable if checked against a shuffled/unconditioned baseline; role rhythms have no literature support. | Symbolic cross-part metrics exist: groove.kick_bass_alignment, complementary_coverage, accent_agreement, onset_collision_density, timing_deviation (src/analysis/metric_groove.cpp:50-69); reachable via MCP evaluate_metrics (calibration.cpp:220-230), not CLI analyze (main.cpp:208). No shuffled-pairing baseline computed anywhere (only pitch-shuffle controls in unit fixtures). | MidiGenesis measures exactly what the literature lacks (onset alignment between generated symbolic parts) but never against a re-paired baseline, so discrimination is unknown. | Real vs randomly re-paired tracks for each groove metric (redteam-C16 reasons[1].must_answer, MuseGAN 0.01-0.10); role-rhythm vs independent-part comparison. | experiment-missing | - |
| R3 | **velocity and timing as parameters.** Velocity/timing are the standard measurable parameters; velocity is renderer-dependent; velocity set via notes, PATCH VELOCITY, song energy. | PATCH VELOCITY parsed (src/mgl/parser.cpp:760-764); song-level `velocity x (0.75 + 0.35 x energy)` (src/generators/song.cpp:251); MGL plan ENERGY passed to engine `energy` param (src/mgl/compiler.cpp:360-362); expression engines shape velocity (src/generators/expression_generation.cpp:95, 102). Drum `energy` did not move mean velocity (X3: 0 of 6). | No strategy param named velocity; drum `energy` is thresholded (0-0.5 identical); no renderer/soundfont named for velocity readings. | Velocity adherence through the routes that do exist (PATCH, song energy, compiled ENERGY) never measured - X3 used isolated previews that bypass song.cpp (node open items); renderer dependence (redteam-C16 reasons[2].must_answer). | both | MG-637 (code present, ledger pending) ENERGY TO realization; MG-623 song.energy_curve_fit (recorded) - partial: measure energy, not velocity adherence. |
| R4 | **style/tempo ranges.** Ranges are soft, style/tempo-relative defaults, reported as fidelity not quality. | Hand-set preset ranges; song generation allows out-of-range tempo with a note (song.cpp:105); AI layer warns beyond +-10% (src/ai/ai.cpp:343-347); genre specialist scores met/missed at 0.01 BPM and proposes a clamp (src/orchestration/genre_specialist.cpp:55-70, 495-510). | One component treats soft ranges as hard targets; ranges not corpus-derived (24 of 52 labelled "general practice convention"). | Range sources vs any tempo corpus; label noise (redteam-C16 reasons[3].must_answer). | software-missing (consistency) + experiment-missing | MG-635 (code present) adds presets/bands but bands are engine-calibrated; MG-634 partial. None makes genre_specialist soft. |

**Claim-level gaps:**
- RQ16 tested only by X3 (density adherence, coarse integer levels; energy weak). No experiment on timing or velocity
  adherence in full compiled songs.
- Red team: claim must be scoped to "set and measured" or show adherence the renderer does not guarantee
  (redteam-C16 strongest_counterargument) - the second option is untested.
- Round-5 review open fixes (review-round5-C16 fixes_needed): BandCondiNet unscreened; narrow blind red team for the
  replaced R2 not yet briefed.

**Candidate Round 6 work (ideas only):**
- experiment: X3b on compiled songs - vary PATCH VELOCITY, section ENERGY and density inside full MGL songs (not
  isolated previews); falsified if mean velocity / notes per bar do not rank-order (rho < 0.8).
- experiment: shuffled-pairing baseline for every groove.* metric on the 24 prose-arm pieces (re-pair tracks across
  pieces); falsified if real-vs-shuffled difference is inside seed noise.
- software: one integer-parameter check on every entry path (CLI preview, pipeline, MGL), plus a "no-effect range"
  warning when a parameter value produces identical output (energy 0-0.5).
- software: make genre_specialist tempo targets soft (tolerance band, "fidelity" wording) to match the paper's claim;
  experiment none needed beyond a unit test.
- experiment: role-rhythm vs independent-part ablation (same plan, drums/bass generated with and without shared role
  context); falsified if kick_bass_alignment does not differ.

---

### C18 - Shared album plan and cross-track constraints
**Revised claim (paper):** A shared album plan, "a design not implemented in MidiGenesis (no album layer)", could state
palette, transformed motif reuse, user-chosen order profiles and similarity-based duplication thresholds and check each
with reported error; only counterparts are measurable in real collections; no coherence or diversity claim; RQ18 blocked,
RQ19 deferred.
**Pillar:** P2

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **palette consistency.** Within-album spectral similarity (audio) is measurable vs a same-artist baseline; MIDI palette is only motivated. | Album bible stores a palette of part/program pairs and validates it (src/composer/album.cpp:278-284); nothing compares track programs with the palette (no `palette` use in src/composer/album_metrics.cpp). Album CLI: `midigenesis_ws album show/set/add-track/sequence/check/metrics/export` (src/cli_ws/ws_cli.cpp:994-1001). | Paper says "no album layer" but one exists on main (ledger pending); the palette constraint is declared, never checked. | Symbolic palette effect: no symbolic counterpart found (no_direct_search C18-R1); program-consistency vs a same-"artist" baseline never computed. Red team (`redteam-C18.json` reasons[0], concede): a MIDI program palette does not carry the timbre the audio studies measured. | both (paper statement stale) | MG-629 (code present, ledger pending) adds the palette field, not a check. |
| R2 | **transformed motif reuse.** Recurrence detected near annotator level only in known families; a plan-level checker matches the known-family setting but its FPR on independent tracks is unmeasured. | `findMotif`: exact semitone intervals of each bible motif in prime, inversion, retrograde, RI at any transposition, on top-note lines of non-drum tracks, rhythm labelled not required (src/composer/album_metrics.cpp:115-160); reported as guard `album.motif_track_coverage` and descriptors (album_metrics.cpp:374-379). Bible motifs are not compiled into tracks; tracks are independent MGL files (album add-track --mgl); bible prompt exists (src/orchestration/prompt_kit.cpp:121-144). | No ornamented/varied matching, no inner-voice search (top-note only), no error rate; short motifs at any transposition and four forms invite chance hits. | FPR on independently composed tracks (redteam-C18 reasons[1].must_answer); inner-voice copies missed (top-note line only); listener link not testable here. | experiment-missing (+ software for error reporting) | MG-630 (code present, ledger pending) built the checker; acceptance tests detection only, not FPR. |
| R3 | **order profiles.** Order shows small regularities vs shuffles; order profiles are user-chosen settings checked against a shuffle distribution, not validated targets. | One fixed template `classic-v1` (album.cpp:254); order rules opener/alternation/interior tempo peak/calmer closer/neighbours distinct (album.cpp:158-184, 664, 673); `sequenceAlbum` searches orders minimising violations then key flow (album.cpp:736). | Not user-chosen (one template, arc shape hard-coded although the paper says no arc is validated); no shuffle distribution is computed, so a "pass" has no chance baseline. | Fraction of random orders that also pass the template (shuffle baseline; claim R3 text); anything a listener would notice (redteam-C18 reasons[2].must_answer). | both | MG-629 (code present) - template only; MG-631/632 judge/preference loops could later compare orders (owner listening, not in scope here). |
| R4 | **duplication screen.** Similarity screens catch near-verbatim copies with method-dependent recall; a pass bounds duplication only. | Album layer has no duplication screen. A library batch screen exists: pairwise Jaccard of invariant fingerprints with a duplicate threshold (src/analysis/diversity.cpp:95-125), only called by diversity search (src/evolution/diversity_search.cpp:219); not reachable from the album CLI. | Threshold constraint named in the claim is absent from the album path; threshold not calibrated against intended reuse. | Threshold calibration so intended motif/palette reuse is not flagged (redteam-C18 reasons[3].must_answer); recall on transposed/mode-changed copies (Sturm); RQ19 deferred "no CLI entry point". | software-missing + experiment-missing | - (no Round 5 feature wires a screen to albums) |

**Claim-level gaps:**
- The paper's revised_claim, node and preregistration (RQ18 blocked "no album layer in product") are now stale: album
  bible, sequencing, arc check, cross-track motif metrics and export exist on main (src/composer/album.cpp,
  album_metrics.cpp; tests/core_standalone/album_check.cpp, album_metrics_check.cpp; tests/fixtures/album/). RQ18 can
  be unblocked offline (no provider calls needed for "shared bible vs independent songs vs shuffled order").
- Red team "what would change": joint satisfiability of palette + motif reuse with a duplication threshold, and an
  error-reported motif checker; neither tested (redteam-C18 strongest_counterargument; CL-02).
- harmonic_signature is stored and validated (album.cpp:266-271) but never checked.

**Candidate Round 6 work (ideas only):**
- experiment: run RQ18 offline on the 4-track fixture album plus generated EPs - shared bible vs independent songs vs
  shuffled order; endpoints motif_track_coverage, recurring_motifs, arc violations; falsified if shared-bible albums do
  not differ from independent songs beyond seed noise.
- experiment: motif-checker FPR - run findMotif for each bible motif over 50+ independently generated tracks that never
  used it; falsified (as a usable guard) if coverage on independent tracks exceeds ~10%; also plant inner-voice copies to
  measure the top-note miss rate.
- experiment: shuffle baseline for the arc check - share of all n! orders of real fixture albums that pass classic-v1;
  falsified as informative if most random orders pass.
- software: palette and harmonic-signature checks in `album check` (program per part vs bible), and a cross-track
  duplication screen (reuse diversity.cpp fingerprints) with threshold and detector recorded in the report.
- software: user-selectable order profiles (template list incl. "none") so the claim's "user-chosen" wording is true.
- paper: update C18 claim/node and preregistration RQ18 status to reflect the shipped album layer once MG-629/630 are
  recorded.

## Pillar P3 - Grounded collaboration (C04, C05, C06)

Helper notes (read-only pass at 089194fa):

> Read-only inventory, 2026-12-03, worktree research-round6-plan-582249. All repo paths are relative to the worktree root.
> Round 5 note: code for many Round 5 features is already merged on this branch (e.g. MG-614 at
> `src/orchestration/coordinator.cpp:35`, MG-619 lint, MG-625 critic diff), but the ledger records only MG-612/618/623/641
> as pass. Column (f) gives the MG ID that closes or partly closes the gap; "(merged, unrecorded)" marks code present here.
> Update 2026-12-03 (`origin/main` a3408665): of the features named here, all except MG-638, MG-639, MG-642 and
> MG-643 are now pass at the batch gate on main a3408665, 2026-12-03 (see the gate status update at the top).
> Cross-cutting code facts used below (all read):
> - Role list: `src/orchestration/coordinator.cpp:29-43` (lead composer, 3 analysts, theorist, 5 MG-614 specialists,
>   transition, independent critic, revision specialist, reviewer). Shared call budget split by `fairCallShare`
>   (`coordinator.cpp:423-437`); per-role tool loop `coordinator.cpp:439-459`.
> - What a specialist role actually contributes: the LLM gets a window brief plus guard facts and returns commentary or
>   stages via the propose tool; the proposal itself is a native offline engine candidate
>   (`src/orchestration/specialist_stage.cpp:366-376`, `:401`, `:403-411`). Revision specialist runs offline
>   (`coordinator.cpp:641-657`).
> - Study harness with variants offline / plan_only / tool_use: `src/orchestration/full_song_workflow.cpp:21-27`, options
>   `include/midigenesis/orchestration/full_song_workflow.h:70-78`; reachable only via the test tool
>   `tests/tools/real_validation.cpp:2350` (`fullsong`) and `:2353` (`aisong`), not product CLI/MCP. `aisong` has no
>   role-list option (roles fixed by `specialist_stage.cpp:193-201`).
> - No single-agent / generalist mode anywhere in `src/`, `include/`, `tests/tools`, `scripts`, `docs/lab/paper/exp`
>   (grep for generalist/single agent: no hits).

### C04 - Specialized agents and multitrack coordination
**Revised claim (paper):** Role prompts, explicit plans, sound external checks and declared scopes can structure a
composition task in one agent or several; separate specialized agents add nothing demonstrated (matched comparisons
mostly parity or loss, AECP the checked-contract exception; music comparisons mixed and unmatched). It is a hypothesis
to test against a budget-matched single agent following the same role partition.
**Pillar:** P3

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Role prompts partition a task; one agent following the same partition is the baseline to beat (OneFlow, CooperBench). | 14 runnable roles staged Plan->Analysis->Proposal->Critique->Revision->Review (`coordinator.cpp:29-43`); GUI AI song flow runs them and reports proposals staged per role (`src/gui/ai_song_flow.cpp:361-363`, `:390-397`). Specialists' notes come from native engines, the LLM only comments or proposes via tools (`specialist_stage.cpp:401-411`). | No single-agent-same-partition arm exists; the "specialization" is largely deterministic engine choice per track, so an LLM role effect is confounded with engine output. | Budget-matched single agent following the same role partition (redteam-C04.json reasons[0].must_answer; argument node C04 "Response"); RQ04 blocked (preregistration.json blocked_arms[1]); "limited by 9-of-20 roles" (baseline.md RQ04 row). | both | MG-614 (merged, unrecorded: roles run, staged counts, "no benefit is claimed"); MG-642 real run (cap). Neither adds the single-agent arm. |
| R2 | A checked upstream plan helps sequential realization; shared across agents only when adherence is checked (AECP); plan errors propagate. | LLM plan is validated and linted before roles run, lint errors refuse and are sent back in one repair turn (`src/orchestration/llm_song_plan.cpp:378-397`, `:532-544`; `include/.../llm_song_plan.h:59` = 1 turn). Roles read the plan via `song.plan` tool (`src/orchestration/role_tools.cpp:35`). | Plan validity is checked; plan *adherence* of role outputs is not (ingestion checks scope/locks only, `src/orchestration/result_ingestion.cpp:127-144`). | "what in MidiGenesis checks that the plan is valid and followed... is that check, not the role split, the mechanism?" (redteam-C04.json reasons[1].must_answer); no plan ablation (C04-R2 argument_note "no MidiGenesis experiment tests"). | both | MG-619 lint (merged), MG-624 refused plan kept, MG-637 directive realization (partly: directives effective or warned); adherence check: - |
| R3 | Sound external checks (tests, deterministic analyzers, lint) expose errors; LLM critic roles not claimed to add anything beyond them. | Independent critic is deterministic metric localization (`src/orchestration/independent_critic.cpp:105-160`); optional LLM only writes commentary or an MGL diff that is "checked, never applied" (`:179-206`). Lint (`src/cli/mgl_cli.cpp:212-220`, MCP `src/mcp/mgl_tools.cpp:177`). | Consistent with the narrowed reason, but the deterministic critic flags deviation from the song's own median (`src/analysis/localization.cpp:136-147`), which misled on 2 of 4 songs (docs/lab/mcp-trial.md:57); no LLM-critic-vs-analyzer comparison. | "state whether MidiGenesis's critic roles add anything beyond its deterministic metric and lint registry" (redteam-C04.json reasons[2].must_answer); same-model self-bias relevant because critic runs on the generator's model (review-round4-C04.json contrary_reviews[14]). | experiment-missing | MG-618 (pass: all gate reasons), MG-631 two-order judge flip rate (partly: measures LLM-judge instability), MG-623 (pass). |
| R4 | Declared scopes reduce spatial conflicts, not semantic ones; no task-success gain. | Parallel batch refuses dependent tasks (`src/orchestration/parallel_roles.cpp:188-192`), detects footprint (cell) overlap and non-applicable patches as conflicts, never forced (`:167-175`, `:265-292`); task conflict view of overlapping scopes (`src/orchestration/task_conflicts.cpp:100-128`); workspace refuses stale/locked (`src/workspace/service.cpp:494-496`, `:509-523`). | Only spatial overlap is checked. A cross-track semantic proxy exists (`arrangement.register_collisions`, `src/analysis/analysis.cpp:439`) but is not a merge check; X4 used sequential whole-score commits, one principal. | "show that MidiGenesis's revision/lock checks catch semantic cross-track conflicts (e.g. harmony clashes between parallel role edits), or limit R4" (redteam-C04.json reasons[3].must_answer); concurrent agents untested (experiments.md X4 Scope; argument node C04 Experiments). | both | MG-638 register planner (partly: flags register overlaps, proposals only); semantic merge check: - |

**Claim-level gaps:**
- RQ04 (role vs generalist vs uncoordinated roles, matched resources) blocked: needs provider calls (preregistration.json blocked_arms[1]; researchquestions.md RQ04).
- Red-team verdict "concede": the claim survives only as a hypothesis; what would change it is a matched single-agent arm (redteam-C04.json proposed_claim_wording).
- SPP effect GPT-4 only, while MidiGenesis targets local Qwen (redteam-C04.json reasons[0].audit.cherry_picking[0]); Qwen made 0 role tool calls in P1a and MG-607 (experiments.md section 4; baseline.md MG-607 row).
- The only provider evidence is unmatched and one run per cell (MG-607: Claude 20 bars for a 60 s brief; baseline.md table).

**Candidate Round 6 work (ideas only):**
- software: a `--roles` / `single_agent` variant in `real_validation aisong` (and the GUI flow behind a lab flag) where one provider call loop receives the same role partition as sections of one prompt, the same tools and the same call/token budget. Falsifier: roles arm does not beat it on checked brief constraints and gate pass at equal budget.
- experiment (offline, 0 USD): uncoordinated roles vs coordinated roles with the native engines only (shuffle track-engine assignment, drop the plan's REGISTERs) to measure how much "coordination" is the plan rather than the roles. Falsifier: register_collisions and gate pass equal across arms.
- software: semantic merge check in `runParallelBatch` - re-measure register collisions / strong-beat chord-tone fit on the merged draft and mark a disjoint-but-clashing patch as a conflict. Falsifier: seeded harmony-clash pairs from parallel windows pass undetected.
- experiment: plan-adherence ablation - feed roles a correct, a perturbed (lint-clean but wrong key/sections) and no plan, mocked and then capped real. Falsifier: output adherence to the brief does not track plan correctness.
- experiment (capped, after MG-642): concurrent role edits through the workspace with two principals to extend X4 to interleaved writers.

---

### C05 - Executable musical tools
**Revised claim (paper):** In text and code agents, fact-returning tools and explicit-rule validators go with fewer
hallucinated facts and rule-breaking edits, and traces support coarse failure classification; whether musical tools
reduce unsupported diagnoses is untested, an 8B model calling tools itself got more wrong answers, key-type facts are
estimates, validators err both ways, and step attribution is unreliable.
**Pillar:** P3

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Tool observations replace guessed facts; sign for small local models not established; derived musical facts are estimates. | Per-role curated tool sets, at most 20 strict tools, propose-only (`src/orchestration/role_tools.cpp:20-29`, `:80`; `src/ai/toolloop.cpp:58`, `include/midigenesis/ai/toolloop.h:20`). Harness-injected guard facts in specialist briefs (`specialist_stage.cpp:366-376`). Study variants plan_only vs tool_use (`full_song_workflow.cpp:21-27`). | Three RQ05 arms (no tools / precomputed facts / tool calls) exist as pieces but no seeded-fault diagnosis harness and no endpoint "unsupported diagnosis". MG-375 tool_use vs plan_only measured metrics/cost, not diagnoses (baseline.md MG-375 rows). | LLM tool-grounded diagnosis on seeded faults (RQ05, preregistration.json blocked_arms[2]); Barkley 8B result vs Qwen (redteam-C05.json reasons[0].audit.missed_contrary[0]); diagnosis tool misleading on 2 of 4 songs (mcp-trial.md:57); key-analyzer error rate on own corpus. | both | MG-614 guard facts (merged, the "precomputed facts" arm), MG-627 MCP usability (merged; scripted agent moves a named guard in <=8 calls), MG-642. Seeded-fault harness: - |
| R2 | Range/diff-bounded edits fail visibly; no task-resolution benefit claimed for scores; X4 committed whole scores. | Agent path uses bounded note patches by note id (add/remove/modify, <=512 ops) checked against scope, locks and ranges (`result_ingestion.cpp:304-336`, `:127-160`, `:419`); `checkNotePatch` on merge (`parallel_roles.cpp:285-292`). Workspace CLI commits whole scores (experiments.md X4 deviation 7). | The bounded path exists but was not the one X4 tested; malformed-patch visibility on the patch path is tested only by unit tests, not measured. | "the commit path tested in X4 replaces the whole score" (C05-R2 argument_note; experiments.md X4); dangling references unwriteable in whole-score path (deviation 7). Red team (`redteam-C05.json` reasons[1], narrow): success of bounded vs whole-score edits and the rate of failed localisation are unmeasured. | experiment-missing | MG-626 (merged: compile_candidate, transaction ops documented); bounded-patch X4 rerun: - |
| R3 | Validation rejects explicit-rule violations; false passes and false rejections conceded; located counterexamples help repair (StruSpec). | MGL validate + lint with fix hints (`mgl_cli.cpp:212-220`); gate reasons (MG-618); ingestion rejects scope/lock/range/schema with codes (`result_ingestion.cpp:127-161`); critic MGL diff refused unless every change cites a flagged fact id and avoids locks (`src/orchestration/prompt_kit.cpp:608-619`); ws CLI refusal codes (`src/cli_ws/ws_cli.cpp:1344`). | Validators exist; their false-pass / false-reject rates against independent labels are unmeasured; X4 invalid class only 24/80 by semantic codes. Fact citation check is structural (cites an id), not whether the change follows from the fact. | "Checks err in both directions" (C05-R3 argument_note); validator error rates (redteam-C05.json reasons[2]); X4 controls ran before locks, false refusals under locks untested (experiments.md X4). | experiment-missing | MG-619 lint (merged; P0/P1a fixtures), MG-618 (pass), MG-622 guards (merged), MG-625 critic diff (merged). |
| R4 | Traces let trained people classify failures coarsely; automated step attribution unreliable. | Durable tool-loop events (started, dispatched, tool_started, tool_result, resolved) in the workspace (`src/workspace/durable_tool_loop.cpp:10-17`); audit record/replay (`src/ai/audit.cpp:1-2`); machine codes for ingest and transport failures (`result_ingestion.cpp:127-161`, `include/midigenesis/ai/provider.h:88-93`). | Traces and codes exist; no failure classification of musical tool traces, no inter-rater or code-vs-cause check (no human study allowed; only coded categories feasible). | "no study of musical tool traces exists" (C05-R4 argument_note); MAST kappa not independent (redteam-C05.json reasons[3]). | experiment-missing | - |

**Claim-level gaps:**
- RQ05 LLM arm blocked (preregistration.json blocked_arms[2]); the planned test "no tools vs precomputed facts vs tool calls; diagnose seeded faults" (researchquestions.md RQ05) has no harness.
- Qwen made 0 tool calls (P1a, MG-607) while Claude made 31/36 and 35: the small-local-model sign the red team asks about is unobserved, not negative (experiments.md section 4).
- Role findings are checked only for scope and size (`result_ingestion.cpp:454-458`), so an unsupported role diagnosis is not detectable in the product except for the critic diff.
- The shipped diagnose/critic compares slices with the song's own median (`localization.cpp:136-147`), the cause of the 2-of-4 misleading result.

**Candidate Round 6 work (ideas only):**
- software: seeded-fault diagnosis harness in `real_validation` (or a `docs/lab` script over MCP): inject known faults (wrong key notes, bar-sum errors, register clash, out-of-range) into corpus songs, ask for a diagnosis under three arms (no tools, harness-injected facts, tool calls) and score each claimed fault against the answer key. Falsifier: tool arms do not lower unsupported-claim rate vs no tools (offline mock first, then capped Claude and Qwen).
- software: "supported diagnosis" check for role findings - require each finding to cite a tool-result id from the recorded loop (as `checkCriticDiff` does) and count uncited findings. Falsifier: uncited rate equals cited-but-wrong rate.
- experiment (0 USD): validator error rates - run lint/gate/ingest on the repaired corpus plus seeded faults and on independently labelled fixtures; report false-pass and false-reject per rule. Falsifier: any rule with false-reject above a set bound.
- experiment (0 USD): rerun X4 through the bounded note-patch path with dangling ids and mixed lock order. Falsifier: any accepted malformed patch.
- software: diagnose against a style band instead of the song's own median (mcp-trial P8), then repeat the 4-song trial. Falsifier: still misleading on pop/rock.

---

### C06 - Bounded critique and revision
**Revised claim (paper):** With a sound deterministic check the reviser cannot edit, a bounded revision loop can raise
satisfaction of the checked constraints, often within a few rounds depending on constraint family and model; gains
depend on the model, resampling is a competitive baseline, and musical quality is untested.
**Pillar:** P3

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Checkable feedback names violations; repair depends on the reviser (exact feedback: 17.4-99.8% across models, 39.3% local); resampling is the baseline. | The only LLM revision loop is plan repair: lint report and failed checks sent back, one turn (`llm_song_plan.cpp:532-544`, `llm_song_plan.h:59`). Critique loop reviser is deterministic seeded regeneration of the flagged region (`src/orchestration/critique_iteration.cpp:147`; `src/orchestration/revision_specialist.cpp:192-199`). Equal-budget guided vs random ablation exists offline (`src/evolution/critic_guided.cpp:371-402`, unit tests only `tests/unit/test_critic_guided.cpp:182`). | No LLM reviser acting on located feedback is measured; per-model repair rate (Claude vs Qwen) and LLM repair vs resampling under the same check are unmeasured. Offline A2 vs A1 (critique removed) was indistinguishable from zero (baseline.md 4.2). | "Does MidiGenesis with local Qwen expect better [than 39.3%]... Hidaka: the feedback loop lost to diverse resampling" (redteam-C06.json reasons[0].must_answer); RQ06 LLM critique needs provider (baseline.md RQ06 row). | both | MG-625 (merged: lint report in the repair turn, critic diffs citing facts; 6-brief plan A/B), MG-642. Repair-vs-resample arm: - |
| R2 | Unrestricted revision damages correct content; confined change accepted only after every satisfied constraint is re-checked (design property, untested). | Commit re-checks only stale base and locks (`src/workspace/service.cpp:494-496`, `:509-523`); revision skips locked regions (`revision_specialist.cpp:120-155`); critique loop accepts a round when finding load drops and finding count does not rise (`critique_iteration.cpp:184-195`). Critic receives intent constraints but computes findings from metric slices only (`independent_critic.cpp:56-61`, `:91`, `:105-160`). | The "re-check every previously satisfied constraint" gate does not exist: brief constraints (tempo, key, length, sections, chords) and guards are not re-checked on accept or commit. | "What guarantees preservation in MidiGenesis: locality, or the full re-check of locked and accepted content?" (redteam-C06.json reasons[1].must_answer); "no counted study tests it" (C06-R2 argument_note). | both | MG-622 (merged: optional gate-pass requirement in evolve tools, partly); constraint re-check gate: - |
| R3 | Small round limit bounds cost; right limit depends on constraint family and model; late budget may be better spent resampling. | Limits are fixed constants: plan repair 1 turn (`llm_song_plan.h:59`); critique loop 1..8 rounds with patience/margin/budget stops (`critique_iteration.cpp:65-72`, `:122-143`); workflow review <=3 rounds (`full_song_workflow.h:77`, `kMaxWorkflowCritiqueRounds = 3` at `:40`); production strategy says 3 rounds (docs/lab/production-strategy.md:18). | No round curve per constraint family or model has been measured; limits are assumed. | "Which MidiGenesis constraints (tempo, length, sections, chords) behave like which family, and will the bound be measured rather than assumed?" (redteam-C06.json reasons[2].must_answer); round limits unmeasured (C06.json gaps). | experiment-missing | - |
| R4 | Only sound checks the reviser cannot see or edit count; they cover only what they specify; LLM judges are not sound. | Checks are deterministic and tools are propose-only (`role_tools.cpp:20-29`, `:80`); critic text claiming listening is dropped (`independent_critic.cpp:233-237`). But the loop's check is a typicality measure (deviation from the song's own median, `localization.cpp:136-147`), not a brief constraint. | The check the loop optimizes is a diagnostic (C13), so "raise satisfaction of checked constraints" is only shown for typicality, which can homogenize; coverage and false-positive rate vs musical judgement unknown. | "What is the coverage and false-positive rate of the MidiGenesis checks" (redteam-C06.json reasons[3].must_answer; redteam-C06.json reasons[3].audit.directness_disputes[0]). | both | MG-622 anti-gaming guards (merged, partly), MG-631 judge flip rate (partly: shows judge instability). Coverage/false-positive: - |

**Claim-level gaps:**
- No X run tests revision (argument node C06 Experiments); RQ06 test "no revision vs random matched proposals vs critique" exists only offline (A1/A2, MG-281) with null result; LLM arm blocked.
- The product's critique-revision loop (`DurableCritiqueLoop`, called from `full_song_workflow.cpp:421-438`) is reachable only through the `real_validation fullsong` test tool; the GUI AI song flow runs one offline revision-specialist pass, no loop.
- Quality clause untested in-domain by design (scope.md exclusions); the counter that loop score rises while quality falls (Pan) cannot be tested without listening, so the paper must keep it as a stated limit.

**Candidate Round 6 work (ideas only):**
- software: a brief-constraint checker (tempo, metre, key, length, sections, requested chords; the X-series endpoints) exposed as the loop's check and as an accept/commit re-check of previously satisfied constraints. Falsifier: seeded revisions that break a satisfied constraint are still accepted.
- experiment (0 USD, then capped): repair vs resample at equal budget - LLM reviser with located lint/constraint feedback vs N fresh plan samples against the same check, per model (Claude, Qwen), per constraint family. Falsifier: resampling matches or beats repair for every family.
- experiment (0 USD): round curves for the deterministic critique loop and plan repair (rounds 1..8) per constraint family on the 24 held-out briefs. Falsifier: gains keep rising past round 3 for some family, so the fixed bound of 3 is wrong.
- experiment (0 USD): critique loop with self-median vs style-band reference, measuring whether accepted rounds lower section contrast or hook recurrence (homogenization). Falsifier: accepted rounds reduce MG-623 contrast metrics.
- software: make `runCriticAblation` reachable from a CLI or MCP tool so RQ06's offline arm is reproducible outside unit tests.

---

#### Biggest gaps in this pillar (helper summary)
1. C04: no single-agent arm exists anywhere (no generalist mode, `aisong` roles fixed), and specialist notes come from native engines, so the matched-budget roles-vs-one-agent test (RQ04) needs software and a cap.
2. C04/C06: commits re-check only stale base and locks; neither plan adherence nor previously satisfied brief constraints nor cross-track semantic clashes (register collisions exist as a metric only) are re-checked.
3. C05: no seeded-fault diagnosis harness for the three RQ05 arms (no tools / injected guard facts / tool calls); role findings are checked for scope only, and Qwen made 0 tool calls, so the small-model sign is unobserved.
4. C06: the only shipped revision loop uses a deterministic reviser optimizing deviation from the song's own median (a C13 diagnostic, misleading on 2 of 4 songs), not brief constraints; LLM repair vs resampling and per-model repair rates are unmeasured.
5. Validator and check error rates (false pass / false reject, coverage) and round-limit curves per constraint family are unmeasured, though most of these are 0 USD offline experiments.

## Pillar P4 - Safe, recorded state (C07, C08, C09, C20)

Helper notes (read-only pass at 089194fa):

> Read-only inventory of the research worktree at HEAD 089194fa. Every file:line below was read. "Read, not tested"
> means a code fact found by reading the code, with no run behind it. Paper sources: argument-nodes/CXX.md,
> lit/CXX.json, lit/review-round4-CXX.json (highest round), lit/redteam-CXX.json, experiments.md, deviations.md,
> preregistration.json, researchquestions.md, artifact-manifest.json.

### C07 - Workspace edit contracts preserve accepted state (at the checked grain)
**Revised claim (paper):** A base-revision check, all-or-nothing commit, commit-time lock checks and typed region
operations keep accepted state unchanged when proposals are stale or touch locked units. Scoped edits change only
their target. This holds only at the checked grain and costs refused valid proposals. Crash atomicity, user-set
locks and scope checks for unlocked material are not established.
**Pillar:** P4

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **stale check.** A commit-time check against the base revision refuses proposals prepared before an intervening commit. The shipped check compares the whole branch head, so it also refuses valid disjoint proposals (rate unmeasured). Draft-branch merges are item-level, with no semantic check. | `prepare()` refuses with `ws.service.stale` when `req.baseToken` differs from the head token (sequence plus envelope hash): src/workspace/service.cpp:493-496, token at :44. Approval carries the proposal's base token: src/workspace/document_bridge.cpp:157-164. Merge conflict kinds are item-level only (both_changed, delete_modify, add_add, locked): src/workspace/merge_conflicts.cpp:27-30. Reachable from CLI (`midigenesis_ws command`, `change.stage`/`change.commit`: src/workspace/commands.cpp:144-154), the studio and agents. | X4 tested only whole older scores with one CLI principal. The paper concedes the false-refusal cost but never counts it. There is no rebase or auto-merge for disjoint proposals, so every concurrent agent proposal on a moved branch is refused. | False-refusal rate on disjoint proposals (redteam-C07 reasons[0].must_answer: "report or concede the false-refusal rate ... Pinckard 108/144 vs 78/144"). Cross-unit semantic staleness on item-level merges (de Jesus 33/99; C07.json gaps). No AI actor and no concurrency in X4 (experiments.md X4 scope). | both | - (MG-614 stages per-track specialist proposals, which raises concurrency but does not measure refusals) |
| R2 | **atomic commit.** All-or-nothing commit leaves committed state unchanged. This is a design property: in-memory, plus a SQLite save path with no paper crash test. Crash atomicity is not claimed. | One `BEGIN IMMEDIATE` write transaction per commit: src/workspace_qt/sqlite_store.cpp:1955. `commit()` writes and then commits one transaction: src/workspace/service.cpp:583-596. WAL plus `synchronous = FULL`; rollback journal only by explicit opt-in: sqlite_store.cpp:1892-1902. Engineering tests (not paper evidence): process kill before and after every statement, plus simulated `ws.store.io` at every statement, with no hardware power cut (tests/workspace_qt/test_workspace_powerloss.cpp:1-12). Also tests/workspace_qt/test_fault_corruption.cpp. | Engineering tests exist, but the paper counts none. There is no failed-fsync, torn-write or power-cut test on Windows/NTFS. X4 has no crash arm. | Crash and fault injection on the commit path (redteam-C07 reasons[1].must_answer: "kill during commit, failed fsync, torn write"). RQ09 crash-injection arm deferred (preregistration.json blocked_arms). MG-351 real power-cut validation still pending (review-round4-C09 engineering_citation_audit). | experiment-missing (the software exists; only an owner hardware power cut is missing) | - |
| R3 | **commit-enforced locks.** Locks enforced at commit, whether or not the model honours them, refuse proposals touching a locked unit (section, track, bar region, note, chord). False-refusal rate unmeasured. User-set locks are not evaluated in music software. | `orch::lockViolations` covers tracks (whole-track equality), notes by id, chords, sections and region locks: src/orchestration/state.cpp:333-370. Only the person may change locks: service.cpp:509-523. **Read, not tested:** the workspace section-lock check compares only the `Section` record (label, type, bars, energy, tension: include/midigenesis/core/score.h:67-76, `operator==` default, compared at state.cpp:363-368). Notes inside a locked section on an unlocked track are not compared at commit. MGL region operations do refuse such edits (src/mgl/transaction.cpp:100-104). | The lock grain differs by path. A whole-score workspace commit (the X4 path, agent proposals) can change notes inside a locked section unless a region lock or track lock covers them, while MGL operations refuse the same edit. X4 locked only tracks, and all X4 controls ran before any lock existed. | False refusals under locks (redteam-C07 reasons[2].must_answer). Controls ran before any lock existed (experiments.md X4; deviations item 15). No study of user-set unit locks (C07.json R3 no_direct_search). Section-lock note protection at commit is untested. | both | - |
| R4 | **edit locality.** Typed region-scoped edits change only their target, by construction in MGL region ops. The workspace commit checks scope only for locked units. Locality is not fit. | `replaceRegion` refuses locked tracks and sections, erases only unlocked notes starting in [s0,s1), clips new notes to the region, and silently drops new notes that overlap a same-pitch note: src/mgl/transaction.cpp:95-125 (drop at :113-115). The workspace commit takes a whole replacement score, so an envelope-level edit to unlocked material outside its intent is accepted (deviations item 7; service.cpp:521-523 checks locks only). | There is no declared-scope check at commit, so locality holds for MGL ops only. Dropped clashing notes inside the target are not reported (read, not tested). No measured leakage on MidiGenesis agent edits. | Share of valid proposals refused (redteam-C07 reasons[3].must_answer). Leakage of envelope-level agent edits outside intent (C07.json R4 note). | both | MG-626 (partly: MCP `mgl.compile_candidate` and transaction ops give agents a typed path; no scope check at commit) |

**Claim-level gaps:**
- Direct music evidence rests on SeraEdit (one author, 20 synthetic scores). R3 has no counted music link
  (review-round4-C07 claims).
- Red team: "Preservation is therefore shown only for the trivial stale case and bought with unmeasured false
  refusals" (redteam-C07 strongest_counterargument). The completion cost (SeraEdit 34/110) has no MidiGenesis
  counterpart.
- The X4 harness was committed after the run, and the order and fault types were not preregistered (deviations item 8).
  The Wilson unit is wrong (cluster bound 0.68-1.00, item 15). 56/80 "invalid" cases are range checks.
- No GUI or MCP path and no AI actor were exercised (X4 scope).

**Candidate Round 6 work (ideas only):**
- experiment: X4b, a disjoint-proposal arm. Two agents propose edits on different tracks from the same base. Measure
  the false-refusal rate of the whole-head check against a per-track check, with locks set before controls.
  Falsified if no valid disjoint proposal is refused.
- software: make the section lock cover the notes in the section's bars at commit, matching MGL `replaceRegion`
  (or document the grain difference), with a negative test where an unlocked-track edit inside a locked section is
  refused.
- software: an optional declared-scope check on `change.commit` (proposal names bars and tracks). Out-of-scope diffs
  are refused or listed. Falsified if leakage still passes in a fixture with an out-of-scope edit.
- experiment: a semantic-staleness probe. Change the harmony on main, then merge a draft bass written against the old
  harmony. Count merges that pass with chord-fit drops (uses existing metrics; no listening).
- software and experiment: rebase-on-stale for disjoint proposals (three-way merge, then re-check), with the completion
  rate before and after on the X4b arm. Falsified if completion does not rise or preservation drops.

---

### C08 - MIDI and MusicXML outputs, enumerable roundtrip differences
**Revised claim (paper):** MIDI and MusicXML outputs use formats that named tools read. Roundtrip differences can be
enumerated after normalisation for a named tool and metric. Lossless or deterministic roundtrip is not claimed. The
only measured roundtrip is MGL (X5, 21/44). No MIDI or MusicXML re-import was run.
**Pillar:** P4

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **MIDI event layer read by named tools.** Note, timing and tempo events form the interchange layer. Meta information is often defaulted, and readers and converters differ, so inspection must name its tools. | The SMF writer emits meter (0x58), the tempo map (0x51) and key plus key changes (0x59): src/midi/smf.cpp:277-290. Export v2 shortens the earlier note at same-pitch overlaps (smf.cpp:231-245), and the bundle reports no notice of this (read, not tested). A product MIDI reader exists, reachable from the CLI (`loadAny`, src/cli/main.cpp:86-94), but its `ImportReport` warnings are discarded there (:92-93). An independent stdlib SMF reader is used only as a CTest oracle (tests/oracles/smf_reader_independent.py:1-15; tests/CMakeLists.txt:605). | No MidiGenesis export was re-read by a third-party tool (MusPy, music21, Partitura) in the paper. The same-pitch overlap rewrite is a silent MIDI-side change. Import warnings are invisible on the CLI. | "In what sense do MidiGenesis exports support cross-tool inspection beyond pitch, onset and tempo, and which tools does the paper commit to?" (redteam-C08 reasons[0].must_answer). | experiment-missing (plus small software: surface import warnings and overlap edits) | MG-626 / MG-629 (export paths only: MIDI blob over MCP, album folder of .mid/.mgl with manifest; no re-import) |
| R2 | **Ticks fix onsets; durations and metre separate.** Onsets are computable from ticks. Durations, metre and metrical level are not fixed, so roundtrip checks compare onsets and pitches separately from durations and metre. | X5 compared canonical note events of MGL compile, decompile and compile only. The decompiler drops same-pitch overlaps with `mgl.decompile.overlap` (src/mgl/decompiler.cpp:44, :365-382), which is the whole 2,521-event loss (experiments.md X5). MIDI export and re-import is reachable today: `midigenesis export` writes `full_composition.mid` (src/export/package.cpp:498), and `mgl decompile FILE.mid` or `analyze FILE.mid` read it back (src/cli/mgl_cli.cpp:51). | The preregistered MIDI export and re-import roundtrip and the tempo/metre map comparison were not run (deviations item 14; preregistration X5). No onset, duration or metre agreement is measured for MidiGenesis. | "What is the measured onset, duration and metre agreement after MIDI export and re-import, and how does it compare with the 13.63% duration error ...?" (redteam-C08 reasons[1].must_answer). | experiment-missing | - |
| R3 | **MusicXML carries notated structure.** MusicXML can encode measures, voices, spelling and markings that MIDI lacks. Whether a file or reader keeps them depends on the encoder and the tool. MidiGenesis lists most of what it drops. | `toMusicXml` (src/export/package.cpp:181-311) skips drum and percussion tracks (:195). Within an onset group it keeps the longest duration (:223) and removes duplicate pitches (:229). It writes the key only at bar 0 from `c.key` (:244, no `keyChanges`) and the tempo only `bpmAt(0)` (:249-250). None of these four drops appears in `unsupported`. `checkMusicXmlStructure` (:314) runs only in the MCP export tool (src/mcp/export_tools.cpp:116) and in tests. The bundle path (CLI `export`, GUI, library) writes `score.musicxml` with no structure check (package.cpp:554-557) and lists only the `unsupported` notes (:537-542). There is no MusicXML reader in the repo. | Silent drops: tempo changes, key changes, within-chord duration differences, duplicate pitches. The structure check is absent on the default export path. No reader re-import. | "Which MusicXML reader does the paper use ... and has it shown that this reader keeps the structures ...?" (redteam-C08 reasons[2].must_answer). The structure check is not on the package path (review-round4-C08 claims; engineering-proposals.md C08 line). | both | - |
| R4 | **Canonical forms make differences enumerable.** Differences are countable for a named tool and metric. Counts vary 2-4x by tool and up to 2.3x by metric. X5 used one comparison only. | X5 canonical note events: docs/lab/paper/exp/common.py (`canonical_events`, imported at exp/x12_run.py:13). `posthoc_x5_losses.py` categorises the losses. Product side: no diff tool beyond workspace item diffs. | One tool and one metric. No second comparison (for example MV2H, a music21 diff or note-onset F1) on the same files. | "Does the conclusion survive a second tool or metric on the same files?" (redteam-C08 reasons[3].must_answer). | experiment-missing | - |

**Claim-level gaps:**
- The red team concession stands: "cross-tool inspection measures the tools, not the music", and the MidiGenesis case
  is "a proposal, not a result" (argument-nodes/C08.md Counterargument).
- The preregistered secondary "categories of reported unsupported semantics" was only reconstructed post hoc
  (deviations item 14).
- Record fixes pending: the Beyer and Dai Table 5 misreading and missing source_url (review-round4-C08 claims).

**Candidate Round 6 work (ideas only):**
- software (C08 package-export proposal): make `toMusicXml` add every drop to `unsupported` (tempo changes after
  bar 0, key changes, within-chord duration differences with counts, duplicate pitches, same-pitch overlap
  shortening in SMF v2). Run `checkMusicXmlStructure` in `exportBundle` and write `structureIssues` into
  `quality_report.json`. Surface `ImportReport` warnings in CLI `analyze` and `export` of .mid. Acceptance: a fixture
  with a tempo change, a key change, a mixed-duration chord and a doubled pitch lists all four, and the bundle
  quality report carries structure issues. Falsified if any known drop is silent.
- experiment: X5b, a MIDI export and re-import roundtrip on the same 44 pieces with the product reader and the
  independent SMF oracle. Report onset, pitch, duration, tempo map and meter map separately. Prediction from the code:
  duration differences concentrate on same-pitch overlaps (SMF v2 rule). Falsified if differences are not explained
  by the listed rules.
- experiment: a third-party reader arm (music21 or Partitura via `python -I`, pinned version) reading the same MIDI
  and MusicXML. Report per-field agreement with a second metric. This shows whether conclusions change with the tool,
  answering redteam R4.
- experiment: a MusicXML structure audit over the bundle exports of the 24 briefs. Count structure issues and silent
  drops before and after the proposal.

---

### C09 - Versioned persistence: recovery, restoration, isolation, transfer (design, not measured)
**Revised claim (paper):** Transactional, versioned persistence is designed to recover the last committed state,
restore stored states exactly, isolate drafts until promotion and transfer data-only snapshots. Each fails often in
measured literature when its assumptions go unverified. History records changes, not causes. Only engineering tests
exist; no paper experiment.
**Pillar:** P4

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **WAL recovery.** Recovery to the last commit is a design property, checked only for the injected faults (kill, simulated write failure, disk-full via page limit, lock, read-only, permission). There is no power-loss or failed-fsync test. | WAL plus `synchronous = FULL` (sqlite_store.cpp:1892-1902). `BEGIN IMMEDIATE` per commit (:1955). Process-kill and simulated-I/O tests: tests/workspace_qt/test_workspace_powerloss.cpp:1-12 (its header says "NO hardware power-cut result"). WAL truncation and damage: tests/workspace_qt/test_fault_corruption.cpp. | Tests are not paper experiments. There is no hardware power cut, real failed fsync or SSD cache test. Windows/NTFS behaviour is assumed. | "Does the MidiGenesis save path survive injected crashes, power loss and failed fsyncs on Windows/NTFS ...?" (redteam-C09 reasons[0].must_answer). RQ09 deferred (preregistration blocked_arms). MG-351 real_validation pending (review-round4-C09). | experiment-missing | - |
| R2 | **Exact restoration of stored states.** A never-overwriting store keeps earlier states addressable for exact restoration. Regeneration and causes are not covered. | Restore refuses unless the proposed envelope hash equals the stored version's hash (service.cpp:531-537). It is reachable from the CLI as `revision.restore` (src/workspace/commands.cpp:155-160). Every-version decode after import is tested in tests/workspace_qt/test_history_portability.cpp. Provider audit stores hashes and model ids only: "No transcript field exists" (include/midigenesis/workspace/provider_audit.h:3-7). Transcripts are off by default (include/midigenesis/workspace/transcripts.h:3, :40). | Restoration is hash-guarded but never measured over a real song history (no paper experiment). History omits prompts and outputs by default. A refused LLM plan's text is not kept. | "Report a measured reconstruction test on MidiGenesis revisions, and say what provenance the history omits" (redteam-C09 reasons[1].must_answer). | experiment-missing | MG-624 (partly: keeps refused plan MGL text as a local draft, so more of the cause is recorded) |
| R3 | **Branch isolation and promotion.** Branches isolate alternatives. Whole-alternative promotion is supported, merging is not. No conflict rate on musical work. | Promotion is a compare-and-commit with the candidate as second parent (include/midigenesis/workspace/candidate_promotion.h:7, :50). Merge refuses without a common ancestor (src/workspace/selective_merge.cpp:244), and its conflict rows are item-level (merge_conflicts.cpp:27-30). The CLI command registry offers `branch.create`, `change.*` and `revision.restore` but no promote or merge (commands.cpp:119-186). Promote and merge are reachable from the GUI only (src/gui/studio_shell.cpp, src/gui/document.cpp). | Promotion and merge cannot be scripted from the CLI or MCP, so a measured experiment needs a harness or the GUI. No conflict rate. | "Has a branch promotion been tested?" and "what happens when main changed since the branch point" (redteam-C09 reasons[2].must_answer). Conflict rate on musical merges (C09.json gaps "Missing measurements"). | both | - |
| R4 | **Data-only archive transfer.** A self-contained archive in open, documented formats transfers. Reading the tables needs the MidiGenesis schema. No second machine or app version tested. | `.mgarchive` is a stored-only ZIP holding `mgarchive.json`, `backup/manifest.json` and `backup/backup.sqlite` (include/midigenesis/workspace/archive.h:5-11). It holds no MIDI, MGL or MusicXML. Fixed DOS date for reproducible bytes (src/workspace/archive_container.cpp:22). Separate-process import into a new folder and profile, byte-equal canonical state, "A real second machine or Windows account is not used" (tests/qt/test_fault_archive_portability.cpp:1-11). | "Open formats" means SQLite plus JSON with a project schema. A reader without MidiGenesis cannot get notes without the schema, and the archive carries no MIDI or MGL rendering of the score. Cross-version import is untested. | "Has an export-import round trip on a second machine or clean profile been run?" (redteam-C09 reasons[3].must_answer). MG-567 real_validation (clean machine) pending (review-round4-C09). | both | MG-629 (partly: album export as .mid/.mgl folder with manifest; workspace archive unchanged) |

**Claim-level gaps:**
- Red team: "The paper must either measure MidiGenesis recovery, revision round trip, branch promotion and archive
  transfer, or present C09 as a design rationale". The paper chose the design rationale (C09.json counterargument).
  No X experiment touches C09.
- R1 has 2 counted links (below the target of 3) and R4 has 0 direct links (review-round4-C09 claims).
- The engineering-test wording has overstatements to fix: "all writes through one writer queue", "real disk-full"
  (review-round4-C09 engineering_citation_audit).

**Candidate Round 6 work (ideas only):**
- experiment: X8 persistence, run without new product code by scripting existing tests as a paper experiment with
  a preregistered unit. N process kills at random statements over real song histories (the X4 workspaces), then
  recovery rate plus exact restoration of every version (hash equality). Falsified by any lost acknowledged commit
  or hash mismatch.
- experiment: an owner-run second-machine transfer. Export a `.mgarchive` on machine A and import it on machine B with
  a different Windows account and app build. Compare canonical state bytes (the MG-567 real_validation). Falsified by
  a byte difference.
- software: put a data-only rendering into the archive (`score/<revision>.mgl` plus `.mid` for named versions, with
  hashes in `mgarchive.json`), so a reader without the schema gets the music. Acceptance: the independent SMF oracle
  reads every archived MIDI.
- software: `branch.promote` and `branch.merge` in the shared command registry (CLI and MCP, person-only, stale-checked),
  so promotion and merges can be measured. Then an experiment: the conflict rate of item-level merges on
  draft-branch alternatives of the 24 briefs.
- software and experiment: a cross-version archive import test (an archive written by release N-1 imported by N, as a
  committed fixture). Falsified if the import fails or the canonical state changes without a declared migration.

---

### C20 - Re-executable deterministic offline path; LLM results recorded, not reproducible
**Revised claim (paper):** Pinned artifacts, stable interfaces and recorded trails make the deterministic offline
path (seeded generation, MGL compilation, export, metrics) re-executable and inspectable. Measured: byte-identical on
one machine and one build (X1). Cross-machine and cross-compiler hashes are proposed. LLM results are recorded, not
reproducible. Repetition is not replication or correctness.
**Pillar:** P4

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **Pinning removes one failure class; X1 one machine.** X1: 72/72 `generate` and 60/60 `mgl compile` pairs byte-identical on one machine, one build. Cross-machine and cross-compiler hashes are proposed. | Platform-independent RNG (xoshiro256**, own distributions: include/midigenesis/core/random.h:1-40). Gaussian uses `std::log`/`std::cos` (src/core/random.cpp:69-74), and about 60 libm calls exist in generators, mgl and evolution: CRT-dependent, a cross-compiler risk (read, not tested). No `/fp` flag is set, so the MSVC default applies. **Existing, unreported cross-compiler evidence:** CI builds with VS 2022 on hosted `windows-2022` (.github/workflows/windows-ci.yml:18, :61-65), while local presets use VS 18 2026 (CMakePresets.json `windows-msvc`). Both run `catalog.cli_reachability`, which compares 292 committed engine-fixture fingerprints (tests/CMakeLists.txt:1499; docs/catalog/fixtures.json), plus `metrics.validity_report` "reproduced exactly" (:499-500) and `catalog.discovery_lab` (tests/tools/lab_tool.cpp:179). Byte-identity tests: `cli.mgl_compile_deterministic_midi` (:1698) and `cli.reproduce` (:1572). | X1 did not use, and the paper does not report, the CI cross-compiler results. Those cover engine fixtures and metrics reports, not full `generate`/`mgl compile` songs. The artifact manifest records the compiler only as "MSVC (CMake CXX compiler id MSVC)", with no version (artifact-manifest.json environment), although preregistration.json `environment` promised the version from the CMake cache. X1 per-pair hashes live in gitignored `out/`. | "Show by measurement that the seeded offline path is bitwise repeatable across runs, machines and MSVC builds (output hashes)" (redteam-C20 reasons[0].must_answer). "No environment perturbation was tried" (experiments.md X1 scope). | experiment-missing (plus a small manifest fix) | MG-639 (indirectly: sccache and a changed project structure alter the build; acceptance is "no behavior change", not output-hash equality) |
| R2 | **Fixed interface isolates a component.** A fixed interface removes implementation confounds. Effects need repeated seeds and data, and hold only within the interface. | The CLI `analyze` exposes 39 of 110 registry metrics (deviations item 5), so the "fixed interface" for metrics is partial. `reproducibilityManifest` records engine version, catalog sha256, engines, `_MSC_FULL_VER`, MIDI export version and the MIDI sha256 (src/export/package.cpp:406-438, compiler at :428). | Metrics outside the 39 are not reachable through the shipped interface (X6 `interval.gap_fill` missing). There is no repeated-seed protocol for component swaps in the platform. | "How does the platform separate a swapped component's effect from seed and data variance ... and from interaction with the fixed MGL, prompts and metric choices?" (redteam-C20 reasons[1].must_answer). | both | MG-623 (done: song-level metrics added to the catalogue; does not add CLI reach for all registry metrics) |
| R3 | **Negatives delimit only what the test could detect.** Each negative result is reported with configuration, runs and the effect it rules out. Single-configuration nulls are inconclusive. | No code. Paper-side: X2 ceiling, X3 truncation (`density` integer silently truncated, deviations item 13), X7 at random-ranking rate (0.68 vs 0.70). | Negative results (MG-287, H2, Qwen tool loop, P1a refusals) lack stated detectable effects and run counts. | "For each reported negative result ... what configuration range or effect size does it rule out, and over how many runs?" (redteam-C20 reasons[2].must_answer). | experiment-missing (analysis) | MG-621 (partly: refuses fractional integer parameters, removing the X3 truncation trap) |
| R4 | **Recorded code, settings and trails enable inspection.** Recorded trails make audit possible, not practised. Documentation is often incomplete. Trails are self-recorded. | `midigenesis reproduce <generation_settings.json>` re-composes from the recorded request and compares the MIDI sha256 (src/cli/main.cpp:394-403; package.cpp:440-460). Coverage: `deterministic = request != nullptr` (:416), so MGL-compiled songs and workspace songs without a compose request are "not reproduced: no compose request recorded". Provider audit is hash-only and transcripts are opt-in (provider_audit.h:3-7; transcripts.h:3), so "what was sent and received" is recorded as hashes plus the linked musical result, not text, by default. | `reproduce` does not cover the MGL path that LLM plans take. The C20 claim "recorded (what was sent and received)" conflicts with C09's "not the full prompts, outputs". By default only hashes and results are kept. X4 harness committed after the run, and X6/X7 values come from unlogged runs (deviations items 8, 9). | "What fraction of the paper's reported results can an outsider regenerate from the released artifacts alone ... and is any check independent of the authors?" (redteam-C20 reasons[3].must_answer). No outsider regeneration (argument-nodes/C20.md). | both | MG-624 (partly: refused plan text kept); MG-631 (flip rate recorded for judges); MG-633 (campaign checkpoint/resume) |

**Claim-level gaps:**
- Red team: "reproducible exactly where nothing of research interest happens"; cross-machine repeatability is
  unmeasured (redteam-C20 strongest_counterargument). Conceded in scope only.
- Recorded LLM plans were never re-realised: X1 used fixtures and briefs, not recorded LLM plans
  (C20.json counterargument). Whether a stored LLM plan re-compiles to the same bytes later is untested.
- argument-map.md lines 27 and 32-33 still lack the one-machine scope (review-round4-C20 node_review; lead action).
- No music-generation reproducibility study in the literature (C20.json gaps).

**Candidate Round 6 work (ideas only):**
- experiment: X1b, cross-machine and cross-compiler hashes, cheap first step. Harvest the existing CI (VS 2022,
  hosted runner) and local gate (VS 2026) results for `catalog.cli_reachability` (292 fingerprints),
  `metrics.validity_report` and `cli.mgl_compile_deterministic_midi`, and report them as evidence of agreement across
  compilers on engine fixtures. Then run the X1 script with the CI-built Release binary (artifact) on the 24 briefs and
  20 fixtures, comparing sha256 to run1. Falsified by any hash difference. Prediction from the code: libm-dependent
  engines (Gaussian, trig) are the likely first divergers.
- software: write the full compiler version (`_MSC_FULL_VER`, CRT version, `/fp` mode) and the CMake-cache compiler
  path into the paper manifest and every `generation_settings.json`. Extend `reproduce` to MGL-compiled songs (record
  the MGL text hash, seed and compiler version, recompile and compare). Acceptance: `reproduce` returns "identical"
  for an MGL corpus song.
- experiment: a re-realisation of recorded LLM plans. Store the P1a/MG-642 accepted MGL plans, recompile them on a later
  build and another machine, and compare MIDI hashes. This shows that LLM-run differences separate from realisation.
  Falsified if the same stored plan yields different bytes.
- experiment: outsider-regeneration coverage. Count the paper's reported numbers that a clean checkout can regenerate
  from `exp/` plus the pinned binaries (results table against artifact manifest). Report the fraction, answering the R4
  must_answer.
- experiment: a libm sensitivity probe. Build the core with `/fp:strict` and `/fp:fast` and compare X1 hashes. This
  gives the bound under which the repeatability claim holds. Falsified if `/fp:fast` leaves all hashes equal (then the
  claim is more robust than stated).

---

#### Biggest gaps in this pillar (helper summary)
1. C08: no MIDI or MusicXML re-import was ever run. The bundle export drops tempo changes, key changes, chord-duration
   differences and duplicate pitches silently, SMF v2 rewrites same-pitch overlaps, and the MusicXML structure check
   runs only on the MCP path. This is the package-export proposal plus experiment X5b.
2. C20: X1 is one machine and one build. CI (VS 2022, hosted runner) and local (VS 2026) already compare 292 engine
   fingerprints and an exact metrics report, an unreported cross-compiler signal. The manifest omits the compiler
   version. `reproduce` does not cover MGL-compiled (LLM-plan) songs.
3. C07: the false-refusal rate of the whole-head stale check and of locks is unmeasured, and X4 controls ran before any
   lock existed. Read, not tested: the workspace section lock protects only section metadata, not the notes in its
   bars, unlike MGL region ops.
4. C09: every property rests on engineering tests, not experiments. Promote and merge are GUI-only (not scriptable via
   CLI or MCP). The archive is SQLite plus schema with no MIDI or MGL rendering, and there is no second-machine or
   cross-version transfer test.
5. Recorded LLM runs: the default audit keeps hashes, not prompts or outputs. C20's "what was sent and received"
   conflicts with C09's wording, and no stored LLM plan has been re-realised to show realisation is repeatable.
   Round 5 (MG-624, 626, 629, 631, 639) touches these edges but closes none.

## Pillar P5 - Bounded operation: privacy, providers, budget (C10, C11, C12)

Helper notes (read-only pass at 089194fa):

> Read-only inventory of worktree `research-round6-plan-582249` (HEAD 089194fa). I read every file:line cited here.
> "Library only" means no caller in src/ outside the defining file (checked with grep). Round 5 status: brief says all but
> MG-612/618/623/641 are pending in the ledger. Where Round 5 code is already merged on this branch (git log shows
> feature commits, ledger state still `pending`), the cell says "merged, unrecorded".
> Update 2026-12-03 (`origin/main` a3408665): of the features named here, all except MG-638, MG-639, MG-642 and
> MG-643 are now pass at the batch gate on main a3408665, 2026-12-03 (see the gate status update at the top).

### C10 - Explicit offline and remote boundaries (RP-127)
**Revised claim (paper):** A design rationale. Explicit offline and remote boundaries can reduce unnecessary network
disclosure: fewer requests, content categories and destinations, and no transcripts kept by default. No traffic capture
has observed this (RQ10 deferred). Only in-process counters cover startup, idle, settings edits and declined consent.
Minimization does not bound inference, there is no privacy guarantee, and after consent the plan goes to the provider
under the provider's retention.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **offline path sends nothing; app-wide egress only in-process.** The offline path sends no provider request. In-process counters (MG-292) show no transport, lookup or network object at startup, idle, settings edits or declined consent. No traffic capture exists. A local server is safe only when bound to loopback. | `evaluateEndpoint` refuses everything in offline mode (src/qt/netpolicy.cpp:98) and admits loopback (:112). Resolved addresses are checked again (:142-151). Tests: offline default with an unchanged counter and no QNetworkAccessManager (tests/gui/test_provider_studio.cpp:152-168); no network in any mode while idle or editing (:170-194); a source scan allows network classes only in qt/llm.cpp and QHostInfo only in qt/netpolicy.cpp (:220-236); declined consent sends nothing (:238). Nothing checks what interface the LM Studio server binds to: no bind or 0.0.0.0 check in src/qt/local_detect.cpp or localserver.cpp. | No observation covers a full offline generation run, or Qt, OS or third-party DLL traffic (FluidSynth, projectM). Loopback-only serving is assumed, never checked. The source scan cannot see non-Qt sockets, such as WinHTTP or a loaded DLL. | Traffic capture of an offline run (redteam-C10.json reasons[0].must_answer: "Show (by traffic capture or a tested no-egress check) that an offline MidiGenesis run opens no outbound connection"). Round 4 found the claim was only partly verified (review-round4-C10.json code_fact_checks[3]). Blocked arm RQ10 (preregistration.json:66). | both | - |
| R2 | **fewer content categories; inference not bounded.** Fewer categories reduce what the recipient gets. Minimization limits volume, not what can be inferred. The personal content of the MidiGenesis plan payload is unmeasured. | `minimalScoreContext` sends tempo, meter, key, sections, chords and per-track role, count and range. It withholds the title and track names unless shared, and never sends metadata (src/ai/privacy.cpp:210-248). `sanitizeRequest` redacts and caps the system prompt, turn text and tool descriptions (:250-258), but not `toolResults[].content`. Tool results are only scanned for raw media (src/ai/context_scope.cpp:299-307). The chain always adds the privacy layer (src/qt/provider_factory.cpp:303). The user sees a declared category list (src/ai/privacy_summary.cpp:23-70) and a payload preview built with the same builders (src/qt/payload.cpp:1,20-25). | The categories are declared, not measured on real payloads. Tool-result text bypasses redaction and the turn cap: whether musical tool output echoes a title or track name withheld by policy is untested. The free-text brief is sent as "instructions of the task" and its content is unmeasured. | Personal content of the MidiGenesis plan payload (redteam-C10.json reasons[1].must_answer: "state that the personal content of the MidiGenesis plan payload is unmeasured"). No category census of real request bodies. | both | MG-624 partly (refused-plan drafts stay local and leave the archive; it does not measure the payload) |
| R3 | **default-deny destinations; proviso on relays.** Allowlisted destinations block exfiltration paths, provided that no allowlisted host relays, redirects or serves attacker content. MidiGenesis refuses redirects but has not checked its hosts for relay endpoints. The allowlist does not limit what reaches the provider. | One built-in allowlist entry, api.anthropic.com:443 (src/qt/netpolicy.cpp:80). Remote calls need HTTPS and an exact host and port match (:122-134). Users can add hosts. Redirects are never followed (src/qt/llm.cpp:68), and any 3xx is refused as `net.redirect` (:146-147). | No check of allowlisted or user-added hosts for relay or user-content endpoints. The tool loop is propose-only, but there is no test of injected instructions in tool results aimed at the allowed provider. | The relay/endpoint audit of allowed hosts (redteam-C10.json reasons[2].must_answer: "state that MidiGenesis's allowlisted hosts have no relay, redirect or user-content endpoints, or that this is unverified"). CaMeL side-channel caveat (same). | experiment-missing | - |
| R4 | **default-off transcript retention.** Chat transcripts often hold personal text, so default-off retention avoids creating a store. It is a settings checkbox, not a prompt. Composition transcript content is unmeasured. Provider retention is not limited. | The "Keep encrypted transcripts" checkbox says "Off by default" (src/gui/transcript_controls.cpp:47-50). The store default is `enabled = false` (include/midigenesis/workspace/transcripts.h:40). Saves are refused when off (src/workspace/transcripts.cpp:64,101). Test: transcriptsOffByDefaultAndRedactedWhenEnabled (tests/gui/test_provider_studio.cpp:145,449). | The mechanism matches the paper. What MidiGenesis transcripts would contain is unmeasured. Nothing measures how often people switch it on: there is no human study, by design. | Content of composition transcripts (redteam-C10.json reasons[3].must_answer). Control paradox, Brandimarte et al., pending re-review (argument-nodes/C10.md). | experiment-missing (content census only) | MG-624 adjacent (same retention rules for refused drafts) |

**Claim-level gaps:**
- RQ10 traffic capture is a blocked arm (preregistration.json:66). It is the red team's main point: "declared boundaries
  are not measured disclosure" (redteam-C10.json strongest_counterargument).
- After consent, the dominant disclosure goes to the provider. No experiment measures payload size or categories per
  stage (plan, role turns, repair turns, tool results).
- The edge C10 -> C04-C06 is flagged as unreciprocated (argument-nodes/C10.md).

**Candidate Round 6 work (ideas only):**
- experiment: capture traffic with Windows `pktmon` or ETW (no third-party download) during a scripted offline
  `fullsong` run and during GUI startup, idle and declined consent. The claim fails if any non-loopback flow appears.
- experiment: synthetic canary test (RQ10's own design). Plant unique canary strings in the title, track names, file
  path, author metadata and brief, run a mocked loopback provider that logs bodies, and count canaries per stage. It
  fails if a withheld category, for example a title through a tool result, reaches the wire.
- software: pass `toolResults[].content` through the same redaction and cap as turns, and add a test with a
  title-echoing tool. Falsified if a withheld title appears in a request body.
- software: a startup check that warns when the detected local server answers on a non-loopback interface.
  Falsified if LM Studio bound to 0.0.0.0 produces no warning.
- experiment: an offline relay audit of the allowlisted host set (static list, no calls): document what is known about
  api.anthropic.com endpoints. Otherwise state "unverified" permanently.

---

### C11 - Provider-neutral comparison layer (RP-128)
**Revised claim (paper):** A design rationale, untested. One task contract, per-provider and pinned-version capability
checks backed by output validation, per-call cost and latency records, and failure categories could make comparisons
between stated configurations (model version, precision, runtime, hardware, provider) easier to interpret. The layer
does not isolate locality. Latency stays descriptive, with cache counts recorded, and results apply to pinned versions
only.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **common task contract; results compare configurations; report spreads over wordings and runs.** Fixed scenarios, prompts and evaluation code hold client choices fixed. The contract still interacts with each model. Report spreads over several prompt wordings and repeated runs. | All providers implement one `ModelProvider::send(StructuredRequest)` (include/midigenesis/ai/provider.h:127-135). `validateRequest` checks the same request shape for every provider (src/ai/provider.cpp:151-189). The plan prompt is a single versioned template (src/orchestration/llm_song_plan.cpp:524-526, kit version option). | One contract exists. Nothing runs several prompt wordings, and no harness reports spreads over repeated runs for one configuration. | Multi-wording and repeat spread (redteam-C11.json reasons[0].must_answer: "Report spreads over several wordings and repeated runs"). Matched Claude vs Qwen arm RQ11 is blocked (preregistration.json:63). | both | MG-628 partly (versioned, hashed prompt text with a plan-quality A/B defined); MG-631 partly (two-order judge flip rate) |
| R2 | **per-provider, pinned-version capability checks plus probes and output validation.** Check capabilities per provider and pinned version, backed by empirical probes and validation of every output. The checks miss silent substitution, but validation catches empty or truncated output. | Capabilities are fixed per provider kind: toolUse, structuredOutput, systemPrompt, maxOutputTokens (include/midigenesis/ai/provider.h:20-33), checked in `validateRequest` (src/ai/provider.cpp:185-188). Output limits come from the Models API, the local server or a capability table (include/midigenesis/ai/model_parameters.h:23-67). The Claude connect step picks the newest Opus by release date (src/ai/claude_connect.cpp:229-245), which is the opposite of pinning. Each plan reply is validated (llm_song_plan.cpp:524-528). | No per-version empirical probe: capabilities are declared per kind, not probed. Model choice floats to the newest Opus. Nothing records the requested model next to the served model to detect drift. | Version drift and substitution checks (redteam-C11.json reasons[1].must_answer). Pinned-versions-only scope is asserted in the claim but not enforced. | software-missing | - |
| R3 | **per-call cost and latency records with stated configuration and cache counts.** Record cost and latency per call with runtime, precision, hardware, cache read/write counts and provider-reported hidden tokens, all labelled as provider statements. Latency stays descriptive. | Cost: per-attempt ledger with user-priced estimates, unknown never zero (include/midigenesis/ai/budget.h:2-8,97-111). Durable reservation and cost per attempt (include/midigenesis/workspace/store.h:241-259), shown only in the GUI panel (src/gui/cost_token_panel.cpp:183). Latency: the chain times each send (src/qt/provider_factory.cpp:116-119), but the value is only shown in the connectivity-check text (src/gui/panels.cpp:864-865). The product audit row has no latency field (store.h:266-289; include/midigenesis/ai/audit.h:40-57). Durable audit sums cache tokens into input (src/workspace/provider_audit.cpp:104). Cache and reasoning counts are kept only in the durable tool-loop record (src/workspace/durable_tool_loop.cpp:45-46). The test tool `real_validation` does log `wall_ms` and `stop_reason` per call (tests/tools/real_validation.cpp:302,318). | The product keeps no per-call latency. Cache read/write is merged in the audit. Runtime, weight format, quantization and hardware are never recorded for the local arm. Cost and token data has no CLI or MCP export: GUI only. | Local-arm configuration variables (redteam-C11.json reasons[2].must_answer: "Name runtime, weight precision and hardware as variables of the local arm"). No interleaved repeated-run latency study. | software-missing | MG-633 partly (merged, unrecorded: campaign reservations visible); MG-642 (real-run records) |
| R4 | **failure categories, counted separately and inside model results; empty or truncated "success" counted as a provider failure.** Separate infrastructure and parse failures from task failures. Report format failures both ways. An empty reply that ended at the token limit (finish_reason length) is a provider failure. | 22 typed failure kinds (include/midigenesis/ai/provider.h:88-93) and typed stop reasons (:72). An empty reply that stopped at max_tokens becomes `LimitExceeded` / `response.truncated`, and a context overflow becomes `ContextExhausted` (src/ai/resilience.cpp:140-158). The plan path marks max_tokens, pause and context stops as `incomplete` (llm_song_plan.cpp:519-523). The durable audit keeps failureKind, code and stopReason per exchange (store.h:277-280). | The categories exist. No report tabulates them per configuration, and no "both ways" (separate plus inside-model) summary exists. A truncated non-empty reply that still parses is not flagged. | Attribution reliability and both-way reporting (redteam-C11.json reasons[3].must_answer, met in code for empty-success). No experiment uses the categories. | experiment-missing (plus a small report tool) | MG-618 (gate reasons, recorded) is adjacent, not provider failures |

**Claim-level gaps:**
- RQ11 matched Claude vs Qwen comparison is blocked (preregistration.json:63). No X experiment includes a provider
  (argument-nodes/C11.md).
- Isolating locality needs the same open weights run locally and hosted, as conceded (redteam-C11.json
  strongest_counterargument). No such arm exists, and the product has no hosted-open-weights path beyond a compatible
  endpoint added to the allowlist.
- The claim's "pinned versions only" scope conflicts with the automatic newest-Opus selection.

**Candidate Round 6 work (ideas only):**
- software: add `latency_ms`, time to first byte, separate cache read/write counts, reasoning tokens, requested model vs
  served model and a local configuration block (runtime, quant, context, GPU name as reported) to the durable audit
  row, with a `midigenesis_ws audit export --json` CLI. Falsified if a mocked run's export lacks any field.
- software: a "pin model" option that records and refuses a served-model mismatch, with the newest-Opus pick shown as
  the default proposal. Falsified if a served id different from the requested id passes silently.
- experiment (0 USD, existing logs): tabulate failure kinds and stop reasons per configuration from
  `.autonomy/evidence/**/wire.jsonl` and `cells.jsonl` (MG-286, MG-375, MG-607). A rough line count already shows
  `length` and `max_tokens` rows. Report infrastructure, format and task failures both ways. Falsified if categories
  cannot be assigned without manual reading.
- experiment (LM Studio, 0 USD): run the same Qwen weights under two runtime or quantization settings, 3 wordings x 5
  repeats on the 4 P1 briefs. Measure the spread of plan acceptance and latency. It tests whether "configuration, not
  locality" matters inside the local arm alone.
- experiment (needs an owner cap): the same open weights local and through one hosted endpoint, the only design that
  addresses locality.

---

### C12 - Budget reservation and bounded calls (RP-129)
**Revised claim (paper):** Caller-side reservation, per-role shares, at-most-once dispatch and stop reasons bound spend
by construction. They make incompleteness that can be detected mechanically visible: cap, timeout, cancellation,
error, unresolved dispatch. They cost completion and throughput, and they miss runs that end normally but incomplete.
No net predictability gain has been measured.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | **caller cap before dispatch; truncation rate must be reported.** The caller caps spend before dispatch, by construction. Caps must be set per model and task, and the truncation (cap-hit) rate reported. MidiGenesis caps are defaults, not set from measured lengths. | Worst-case preflight on requests, input upper bound, max output, cost and duration, with fail-closed approval (src/ai/budget.cpp:232-262). The send loop records every attempt (:332-366). Durable reservation per attempt (include/midigenesis/workspace/store.h:241-259; src/workspace/provider_budget.cpp:195-225). Default per-request caps: Claude 8192, "raise it in Advanced if replies are cut off" (src/ai/model_parameters.cpp:190-197); local reasoning models get twice the share (:198-203). | Caps are fixed defaults, not derived from output-length distributions. The product never computes a cap-hit rate, although the audit keeps stopReason per exchange (store.h:277). | Cap-hit rate (redteam-C12.json reasons[0].must_answer: "report how often calls end at the cap"). C12.json gaps: "the cap-hit (truncation) rate is not reported". Existing logs are an unused source: real-runs-20261201 has 17 `max_tokens` of 1,464 stop-reason rows, and MG-375 has 243 `length` rows (my rough count, duplicates across files not removed). | both | MG-642 (real-run evidence; cap-hit only if added) |
| R2 | **per-role shares insulate roles; static shares can starve; check before a multi-call step.** A share caps one role's use, by construction. Evidence comes from serving, not spend. Shares should be checked before a multi-call step, and they are not shown to beat adaptive allocation. | Coordinator: per-role call cap and session call and token budgets, with a fair share of the remaining calls (src/orchestration/coordinator.cpp:406-418,423-432). Past the step budget, roles are skipped and logged and the session ends `budget_exhausted` (:736-742,368). When the budget is spent, later roles run offline and the switch is logged (:409-413). Durable per-role budget admission at reservation (src/workspace/provider_budget.cpp:168,210-218). Campaign role budgets for claude and qwen (src/orchestration/batch_campaign.cpp:595-597). | No up-front check of a whole multi-call plan against a role's share. No adaptive allocator to compare with. A budget-spent role falling back to offline is logged but not counted as incompleteness. | Static vs adaptive allocation, and what a role does when its share runs out mid-plan (redteam-C12.json reasons[1].must_answer, TAB). Matched-budget roles vs single agent (RQ04, blocked, preregistration.json:61). | both | MG-614 partly ("sharing the generation call budget fairly"; merged commit exists); MG-633 (merged, unrecorded) |
| R3 | **at-most-once: record before dispatch, no automatic resend of uncertain requests.** Record the request before dispatch and leave resend to the user. This trades completion for spend safety. The post-execution failure rate is unmeasured. Billed automatic resend is limited to rate limits (at most 5). Only the local loopback plan path resends after any error. | Ambiguous outcomes (timeout, network error, cut stream) are classed `Ambiguous` and go to `AskPerson` (src/workspace/retry_policy.cpp:73-74,95). The UI shows "uncertain (a request may have been sent)" (src/gui/queue_controls_panel.cpp:26) and the retry button says "Retry (may charge again)" (src/gui/composer_session.cpp:971). Rate-limit-only policy (src/ai/resilience.cpp:31-40); retries limited to 0..5 (src/ai/budget.cpp:98). The local plan loop resends after any provider error (src/ai/ai.cpp:254-279). **Discrepancy:** the durable policy classes 500/502/503 with `retryable` as `Transient` (retry_policy.cpp:60-63) and auto-retries up to 2 times (`kDefaultAutomaticAttempts = 3`, include/midigenesis/workspace/retry_policy.h:45; retry_policy.cpp:94). Its runner `runWithRetryPolicy` (:424) has no caller in src/ (library plus tests/core_standalone only), so the paper's statement holds for reachable paths only. | The fraction of work left incomplete and the post-execution failure rate are unmeasured. The paper's "limited to rate-limit refusals" should name the unreachable 5xx auto-retry or the code should drop it. | Incident-driven incompleteness (redteam-C12.json reasons[2].must_answer: "what fraction of MidiGenesis calls would no-resend leave incomplete"). | both | MG-633 (merged, unrecorded: "uncertain requests never resent", mocked resume) |
| R4 | **stop reasons expose only mechanical incompleteness; check completion against state.** Stop reasons show cap, timeout, cancellation and error. A normally ended reply is checked only structurally (MGL validate, lint, at least one section) and then approved by the person. Nothing compares it with the requested sections or length. | max_tokens, pause and context stops are marked `incomplete` (src/orchestration/llm_song_plan.cpp:519-523). Normal replies go to `checkLlmPlanReply` (:524-528). A role answer truncated at the token budget fails (src/orchestration/role.cpp:400). Typed failures for empty or context-cut replies (src/ai/resilience.cpp:140-158). | No check compares a normally ended plan with the brief's requested sections, length or tempo, although P1 observed off-tempo plans (experiments.md:183-186). | Normal-but-incomplete detection (redteam-C12.json reasons[3].must_answer: "State which MidiGenesis check catches a role that ends normally with an incomplete section"). Whether people notice stop reasons is untested: no human study, by design. | both | MG-637 partly (plan directives realized or flagged as having no effect); MG-619 partly (lint); MG-625 (lint errors returned in the repair turn) |

**Claim-level gaps:**
- No X experiment tests C12, network or spend (argument-nodes/C12.md). RQ12 calls for "offline mocked failures, resource
  ceilings and existing approved logs" and was never run, although it needs no spend.
- Net predictability is unmeasured: spend variance vs completion variance in matched settings (redteam-C12.json
  strongest_counterargument).
- The edges to C04-C06 and C09 are unreciprocated (argument-nodes/C12.md).

**Candidate Round 6 work (ideas only):**
- experiment (0 USD, existing logs): compute the cap-hit rate per provider, model and role from
  `.autonomy/evidence/**/wire.jsonl` and `real-runs-20261201/spend.jsonl` after deduplicating by request hash, and set
  it against the default caps (8192 for Claude, 2x for local reasoning models). Falsified if the rate is near 0 for
  Claude and high for Qwen, which would show one default does not fit both.
- experiment (RQ12, offline): a mocked fault grid (timeouts, 5xx, cut streams, rate limits, normal-but-short replies)
  run through the real provider chain and coordinator, with completion rate, spend and stop-reason distribution per
  policy (no-resend vs a single delayed user-visible retry). The claim fails if no-resend does not reduce duplicate
  charges in the mock while lowering completion.
- software: a completion check that compares a normally ended plan with the brief's requested sections, bars and tempo
  and books a mismatch as `incomplete.requested_form`. Falsified on mocked short replies that pass undetected.
- software: a cap-hit counter and a per-role "share left vs plan need" check before a multi-call step (redteam R2), with
  the offline fallback after budget exhaustion counted as incompleteness in the session summary.
- software or doc: remove or document the unreachable automatic 5xx retry in `runWithRetryPolicy`
  (retry_policy.cpp:60-63,94) so the code matches the paper's "rate limits only".

---

#### Biggest gaps in this pillar (helper summary)
1. C10: there is no traffic capture or canary test (RQ10 blocked). Tool-result text skips redaction and caps (src/ai/privacy.cpp:250-258), and nothing checks that the local server binds to loopback.
2. C11: the product records no per-call latency, merges cache counts and records no local runtime or quantization. Capabilities are declared per kind, not probed per version, and the newest-Opus auto-pick conflicts with "pinned versions only".
3. C11/C12: the failure and stop-reason categories exist in code and logs but no report or experiment uses them. Existing evidence jsonl already holds stop_reason, wall_ms and cache tokens, enough for a 0 USD analysis.
4. C12: the cap-hit rate, the incomplete fraction under no-resend and normal-but-incomplete plans are unmeasured. RQ12 (offline mocked failures) needs no spend and was never run.
5. C12-R3 wording vs code: a library-only durable policy auto-retries 5xx twice (retry_policy.cpp:60-63,94). It is unreachable from src/ today, but the paper's "rate limits only" statement should say so.

## Pillar P5 - Honest evaluation: metrics, selection, provenance (C13, C14, C19)

Helper notes (read-only pass at 089194fa):

> Read-only inventory, 2026-12-03. Repo: research-round6-plan-582249 worktree. All file:line cites were read in this pass.
> Round 5 column: MG-622, MG-634, MG-635 code is already in the tree (`src/evolution/melody_guards.cpp`, `src/cli/main.cpp:237-257`,
> `src/analysis/analysis.cpp:654-680`). Per the brief, their ledger records are still pending.

### C13 - Symbolic metrics are diagnostics, not universal quality measures
**Revised claim (paper):** Each symbolic metric is built for one chosen construct. Whether it captures that construct has to be checked metric by metric, and a value means something only against a matched genre or corpus reference. Strong optimisation can exploit a metric. Distribution metrics can rank whole systems as listener panels do, but that does not license judging single pieces, and single pieces are what MidiGenesis scores.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | No metric stands for overall quality, and construct capture must be checked per metric. X6 checked 5 pitch metrics: 5 of 5 passed, velocity invariance partly failed, and 2 metrics were misassigned. | The registry holds 110 metrics. Each MetricSpec has formula, direction ("never better"), unknownWhen, overlap and source fields, but no field for validity status or construct-check result (`include/midigenesis/analysis/metric_registry.h:30-48`). CLI `analyze` reports only the 39 baseline metrics (`src/cli/main.cpp:208`) and prints "not aesthetic judgements" (`:264`). The MG-287 validity study (`src/analysis/metric_validity.cpp:1`) is reachable only from test tools (`tests/tools/validity_tool.cpp:18`). | Construct capture has been checked for 5 of 110 metrics. The product never shows per-metric validity status, and X6 could not reach 71 registry metrics through the CLI (deviations.md item 5). | Construct capture beyond X6. No symbolic per-piece metric-to-listener validation exists (C13.json gaps). The red team asks why the metrics are "only diagnostics" if FMD-type metrics rank systems as listeners do (redteam-C13.json reasons[0].must_answer). | both | - (MG-617 and MG-623 add or rescope metrics; none validates them) |
| R2 | Values are interpretable only against a matched genre/corpus reference. The encoding effect is shown only for embedding metrics, and none of ours are embedding metrics. | Calibration bands come from original synthetic pieces, not a corpus (`src/analysis/calibration.cpp:1-2`). The composite uses a per-genre weight profile (`src/analysis/analysis.cpp:654-680`). `analyze` takes the profile from the project's preset or an announced default (`src/cli/main.cpp:237-257`). `evaluate.metrics` reports below/within/above a calibrated or advisory band (`src/mcp/evaluation_tools.cpp:623-631`). | The "matched reference" is a set of synthetic, rule-built pieces and a fixed weight table, not a genre corpus. How well the synthetic bands match real genre distributions is unknown. X7 used `progressive_trance` for 190 of 240 pieces. | No test of whether the calibration bands move when the reference changes. The red team asks which metrics are embedding-based; review-round4-C13 verified none are. No hand-crafted encoding test was run (C13.json gaps). | experiment-missing | MG-634 (profile per preset) and MG-635 (calibrated bands for 5 genres) partly; both are still synthetic |
| R3 | Hard optimisation can exploit proxies, and the risk grows with pressure and pool size. MidiGenesis iterates selection, so exploitation is a live risk. | MG-622 guards: hard and soft melody bands plus guard objectives, on by default in evolve.search, evolve.rank and evolve.refine (`include/midigenesis/evolution/melody_guards.h:2-10`; `src/mcp/evolution_tools.cpp:963-966`). The CLI `campaign` evolves on the unguarded composite (`src/evolution/campaign.cpp:160-164`). Only `melody_guards.cpp` and `evolution_tools.cpp` include the guards. Local refinement has hill-climb, beam, annealing and Pareto modes (`src/evolution/local_refinement.cpp:41`). | Guards cover the MCP evolution tools only. Campaigns and staged campaigns optimise the composite with no guard. The bands are heuristic (melody_guards.h:9-10). No measurement shows whether guarded search still games other metrics. | The size of exploitation under MidiGenesis's own pressure (KL or effective pool) was never measured; only the mcp-trial A4/G4 oscillation case exists (docs/lab/mcp-trial.md:23). Review-round4-C13 found the old note wrongly treated X7's best-of-10 as the only pressure. Red team (`redteam-C13.json` reasons[2], narrow): moderate optimisation may help, so the dose-response of guarded vs unguarded pressure on held-out metrics is the missing measurement. | both | MG-622 partly (MCP paths only) |
| R4 | Values carry seed and sampling uncertainty of about 1-2% CoV. Report intervals and sample budgets. Missing values bias complete-case comparisons. | Metrics return unknown and confidence, never a silent 0 (`src/analysis/calibration.cpp:233-236`). `evaluate.uncertainty` runs a perturbation sweep (transpose/tempo/velocity/thin) plus a confidence summary (`src/mcp/evaluation_tools.cpp:529-580`), with no seed variance. The composite drops unknown metrics and renormalises over the known weights, reporting coverage (`src/analysis/analysis.cpp:734-750`). Bootstrap and paired statistics are used only by the MG-286/287 test tools (`src/analysis/paired_stats.cpp:1`). | No shipped path reports seed-to-seed variance or intervals for a metric or composite. The composite's renormalisation is complete-case deletion per metric, so a piece with fewer known metrics is still ranked against fully known pieces. | No CoV of MidiGenesis metrics across seeds. No missingness rate per metric (X6 secondary endpoint; preregistration `missingness`). The red team asks for the size, not just existence (redteam-C13.json reasons[3].must_answer). | both | - |

**Claim-level gaps:**
- The red team's strongest counterargument (system-level agreement) is conceded. The only distinguishing premise, that MidiGenesis judges single candidates, is a design fact, and per-piece validity is out of scope by protocol (scope.md:29-30).
- `interval.gap_fill` could not be measured in X6. 71 of 110 metrics cannot be reached from the CLI, so any CLI-based paper experiment sees about a third of the registry.
- The MG-287 replication disagreed on leap recovery and phrase development, and the cause is unknown (experiments.md X6).
- Sturm's validity papers have not been read (C13.json gaps).

**Candidate Round 6 work (ideas only):**
- software: add a per-metric `validity` record (construct check, perturbation verdicts, last study id) to the registry and show it in `evaluate.metrics` and `metrics.catalog`. Falsified if fewer than all X6-tested metrics carry their verdict.
- software: a CLI `analyze --all` (full registry) and `analyze --seeds N` reporting metric mean, SD and interval across seeds. Falsified if X6/X7 still cannot reach the registry metrics.
- experiment: a seed-CoV study of the 110 metrics on 24 briefs x 10 seeds. Falsified if the median CoV is far below 1-2%, which would make R4's warning moot for MidiGenesis.
- experiment: an exploitation probe running unguarded vs guarded `campaign`/evolve.search at rising evaluation budgets, tracking unoptimised held-out metrics (interval entropy, pitch range, note count). R3 is falsified for MidiGenesis if held-out metrics do not degrade as the optimised composite rises.
- software: apply the MG-622 guards to `campaign` and `staged_campaign` (or announce that they are unguarded).

### C14 - Pareto search vs an unqualified single score
**Revised claim (paper):** When a few objectives truly conflict and the pool is big enough to fill the front, nondominated selection with diversity maintenance can keep trade-offs that one fixed weighted sum throws away. A Chebyshev score or a weight sweep covers much of that. Better music is not shown, and X7 did not meet the condition: objectives were nearly unrelated, pools held 10, and a median 8 of 10 were nondominated.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Conflict is pair-specific and must be measured per pair on the ranked candidates. In X7 the median \|rho\| was at most 0.22, and the strongest pair (chord-tone vs groove) had rho -0.22. | No product code computes objective correlations or flags conflict within a pool. Spearman and Kendall exist only in `src/analysis/metric_validity.cpp` (test-tool path). evolve.rank accepts any caller objectives (`src/mcp/evolution_tools.cpp:1018-1024`). X7 computed the correlations in a research script (`docs/lab/paper/exp/x567_run.py:205-208`). | The product applies Pareto regardless of whether its objectives conflict, and gives no conflict diagnostic. | Only X7's 5 objectives on one arm were tested. "What justifies a Pareto layer rather than measuring conflict first" (redteam-C14.json reasons[0].must_answer). | both | - |
| R2 | A nondominated set keeps several points where a fixed weighted sum keeps one. Conceded: sweeps and Chebyshev scores reach them, and 10 candidates are a sparse sample of a 5-objective front. | Pareto fronts plus crowding in `rankCandidates` (`src/analysis/ranking.cpp:40-51`, `:118-131`). Within a front, candidates are ordered by weighted preference score first and crowding second (`:133-140`). Callers: evolve.search (`src/mcp/evolution_tools.cpp:398-403`), evolve.rank, revision specialist, discovery lab, guards. The single composite drives `analyze`, campaigns, GUI variations and the QualityDashboard, whose user-editable weights act as a manual sweep (`src/gui/panels.cpp:272-282`). No Chebyshev scalarization exists (grep: none). | Two rankers run side by side and have never been compared on product paths. X7 compared its own Python dominance (x567_run.py:194-197) with the `analyze` composite, not `rankCandidates`. Composite weights were never varied (deviations.md item 16). No Chebyshev or sweep baseline exists. | "What does the ND subset of 10 retain that a few weightings or Chebyshev would not" (redteam-C14.json reasons[1].must_answer). Composite weight sensitivity was not run (deviations.md 16). No pool large enough to fill the front was tested. | both | MG-632 partly (learned ranking weights, not a sweep) |
| R3 | One elite per region keeps distinct alternatives, if the region/similarity measure captures musical difference; this is untested in music. | The ranking archive uses RMS distance in objective space (`src/analysis/ranking.cpp:142-157`), not musical similarity. Variant ranking (GUI, MG-506) applies MMR with fingerprint Jaccard similarity (`src/orchestration/variant_ranking.cpp:214`, `:225-246`). MAP-Elites/novelty search on compositions (`src/evolution/diversity_search.cpp:194`) has test callers only (`tests/unit/test_diversity_search.cpp:199`). | QD search is library-only. Crowding only breaks ties after the weighted score. The fingerprint similarity used for near-duplicate suppression has never been validated against musically distinct candidates. | "What evidence shows the similarity measure separates musically distinct candidates rather than metric noise" (redteam-C14.json reasons[2].must_answer). R3 is untested (C14 node). | both | - |
| R4 | Unknown values need explicit handling when they are frequent. Explicit handling mattered little at 5% missing. | Explicit policy: Incomparable (default) or Pessimistic (`include/midigenesis/analysis/ranking.h:28-31`; `src/mcp/evolution_tools.cpp:646`). evolve.compare uses Incomparable (`src/mcp/evaluation_tools.cpp:507-513`). Variant ranking puts unknowns last (`src/orchestration/variant_ranking.cpp:190`, `:225-228`). The QD descriptor imputes unknown as 0.5 (`src/evolution/diversity_search.cpp:187`). The composite renormalises over known metrics (`src/analysis/analysis.cpp:741`). X7 dropped any candidate with a missing objective (`x567_run.py:186-187`). | The product has explicit policies, but nobody has measured the missingness rate per pool or whether the policies change rankings. Policies are inconsistent: incomparable, last, imputed 0.5 and renormalise. | "How often are objective values unknown per pool, and does the ranking change under explicit treatment vs imputation" (redteam-C14.json reasons[3].must_answer; C14.json gaps). | experiment-missing | - |

**Claim-level gaps:**
- The counterargument (RP-151) is conceded for MidiGenesis's regime. The claim now holds only under a condition the product has never met (few conflicting objectives, large pools).
- X7's composite weights were fixed, so the tau endpoint does not measure the composite's own weight sensitivity (deviations.md 16).
- The evolve.search hard caps (population <= 16, evaluations <= 64; `src/mcp/evolution_tools.cpp:1147-1150`) keep pools far below the roughly 625 points a 5-objective front needs.
- Better music from Pareto retention is explicitly not claimed. No listening arm exists.

**Candidate Round 6 work (ideas only):**
- experiment: X7b, a matched comparison on the same pools of `rankCandidates` (shipped evolve.rank) vs composite vs Chebyshev vs a 10-weight sweep, measuring distinct trade-offs kept in the top-k. C14 is falsified for the product if Chebyshev or the sweep keeps every ND point Pareto keeps.
- experiment: build pools of 64 from evolve.search with 2 deliberately conflicting objectives (for example stepwise ratio vs interval entropy). The condition is falsified if the conflicting pair still shows \|rho\| below 0.2.
- software: an objective-conflict diagnostic in evolve.rank (pairwise Spearman on the pool, plus a warning when nearly all candidates are ND). Falsified if it never fires on the X7 pools.
- experiment: validate the fingerprint near-duplicate threshold against transformed variants of the same piece (seed change, re-voicing, re-rhythm). R3's premise is falsified if similarity does not separate same-hook variants from distinct songs.
- experiment: a missingness audit of objective unknown rates across 240 pieces, re-ranking under incomparable vs pessimistic vs imputed. R4 is moot for MidiGenesis if unknowns stay under 5% or rankings agree with tau above 0.9.

### C19 - Provenance and similarity screening: an auditable record and a near-literal screen, not overlap-risk assessment
**Revised claim (paper):** Provenance makes the deterministic part of composition auditable: plan, engine version, seed and validated edits. A library similarity screen against approved references can flag near-literal top-line overlap at an unmeasured error rate. Neither traces material an LLM imports from its training data. Labels are user declarations checked only for form, and nothing here proves originality, lawful use or quality.
**Pillar:** P5

| Reason | (a) Paper says | (b) Code does (file:line) | (c) Gap | (d) Unmeasured / untested (source) | (e) Type | (f) Round 5 |
|---|---|---|---|---|---|---|
| R1 | Recorded lineage (plan text, engine version, seed, validated edits) can be queried and differenced. It does not trace LLM training-data material. | RevisionRecord stores envelope, score, plan, constraint and lock hashes, author, reason, scope and parents (`include/midigenesis/workspace/store.h:53-66`). The app version is stored once per workspace (`store.h:34-40`), not per revision. PlanProvenance stores provider, model, attempts, request digests, reply/MGL/brief hashes and fallback reason (`include/midigenesis/orchestration/llm_song_plan.h:144-160`). CandidateProvenance stores role, provider profile, model and mock (`include/midigenesis/orchestration/candidate_store.h:36-42`). | I found no per-revision engine or build version: the version is per workspace and on the lock holder. The paper's "engine version" is therefore only workspace-level. No query or diff tool over provenance was found in this pass. LLM-imported material is invisible, as conceded. | R1 has no direct support (C19.json no_direct_search). X1 ran on one machine only, so cross-machine hashes are untested (C19 node). Whether a revision diff locates an edit was never measured. Red team (`redteam-C19.json` reasons[0], narrow): provenance cannot trace material reproduced inside the model; the overlap base rate of LLM plans is unmeasured. | both | MG-624 partly (refused-plan drafts kept); MG-642 (real-run provenance) |
| R2 | The similarity screen flags near-literal overlap with approved references at an unmeasured error rate. Re-rhythmed, ornamented, inner-voice or out-of-set borrowings pass. | `screenOriginality`: top line per pitched track (highest note per onset), 6-gram hashes of (interval, duration-ratio), overlap = shared / reference grams, flagged at >= 0.35 by default (`src/analysis/analysis.cpp:622-640`; `include/midigenesis/analysis/analysis.h:84-86`). The report holds matches, maxOverlap, flagged and a disclaimer, but no threshold or detector name (`analysis.h:85`). Callers are tests only (`tests/unit/test_analysis.cpp:245`). MG-270 `analyzeBatchDiversity` (`include/midigenesis/analysis/diversity.h:99`) is called with an empty reference list by the QD search (`src/evolution/diversity_search.cpp:219`). | No GUI, CLI or MCP path runs the screen, and the report omits threshold and detector. The 0.35 cutoff is uncalibrated. RQ19 is deferred because it has "no CLI entry point" (preregistration.json blocked_arms[7]). | Recall and false-alarm rate on transposed, re-rhythmed, re-harmonised and inner-voice copies, against a base rate of normal borrowing (redteam-C19.json reasons[1].must_answer). Inner-voice copy detection is untested. | both | - |
| R3 | Licence and reference labels are user declarations checked only for form. Audits find published licence metadata mostly missing or wrong. | `ReferenceCorpus::add` accepts "original" or "approved:*" labels and keeps only the fingerprint, discarding the label (`src/analysis/analysis.cpp:615-619`). MG-270 accepts original, project:fixture or project:output (`src/analysis/diversity.cpp:41`). An approved SoundFont needs license, sha256 and approver fields to be present (`src/export/package.cpp:47-50`). An archive licence must be non-empty, bounded and free of control characters (`src/workspace/archive.cpp:50-55`). | This is form-only checking, as the paper says. The label is discarded, so a screen result cannot say which declared sources it covered. | Nothing verifies a declaration. The red team asks what, if anything, verifies them (redteam-C19.json reasons[2].must_answer). | software-missing | - |
| R4 | Novelty is not merit, so a clean screen does not show merit. "Not originality" rests on R2. | The disclaimers say "not a legal determination", and the package says "no originality or noninfringement guarantee" (`src/analysis/analysis.cpp:624`; `src/export/package.cpp:536`). | None in code: disclaimers are present. The paper's text must keep R4 tied to "not merit" only. | No computational test is applicable. Listening is out of scope (scope.md:29). | none | - |

**Claim-level gaps:**
- The strongest counterargument (LLM-imported material) is conceded. The only control the paper offers is a similarity screen that the product does not ship, so the screen half of C19 is a design capability only.
- The blocked arm RQ19 (screening error rates) needs a product entry point (preregistration.json blocked_arms[7]).
- X4's invalid class includes 56 exit-4 parameter refusals among its 80 cases (24 of 80 if only exit codes 5 and 7 count). The paper text must say so (review-round4-C19).
- No music study of memorisation in LLM-written plans was found (C19.json gaps).

**Candidate Round 6 work (ideas only):**
- software: the C19 backlog proposal. Expose the screen on CLI and MCP (`analyze --screen REFS` / `evaluate.originality`), keep the reference labels, and record detector id, n-gram size and threshold in every report. Falsified if a screen result cannot be reproduced from its stored record.
- experiment: RQ19, the screen's error rates. Use original fixtures plus programmatic transforms (transpose, re-rhythm, ornament, move to an inner voice, reharmonise) as positives, and different seeds/briefs as negatives. Report recall and false alarms per transform at 0.35 and a threshold curve. The "near-literal" wording is falsified if transposed-copy recall is below about 0.9 or false alarms between distinct seeds exceed about 5%.
- software: an all-voices fingerprint option (per-voice lines, not only the top line) to close the inner-voice gap. Measure the recall gain on the RQ19 set.
- experiment: a cross-machine determinism and provenance replay. Regenerate X1 on a second machine and from the revision record alone. R1's "auditable" premise is falsified if any byte differs without a recorded cause.
- software: store the engine/build version per revision (not only per workspace) so that lineage across upgrades can be audited.
- experiment (offline, no spend): screen the existing P1, MG-286 and song-trial LLM-planned outputs against the project's own fixture corpus as a base-rate audit. This is not training-data attribution and must be labelled so.
