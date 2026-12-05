# RP-177 opportunities, theme A: symbolic generation, constraint solving and search

Tree read: a1ce75bd (research/paper worktree; `git diff --stat 8bd65cb9 a1ce75bd -- src include` is empty, so every
code reference below holds at 8bd65cb9 too)
RP-176 reread files read: reread-C11.json (arrived while writing; its three engineering_opportunities concern
prompt variants, reasoning-effort mapping and token/cost frontiers, all theme B/C, none theme A); no other reread file
present at the final check, 2026-12-04
Literature queries: OpenAlex (shared throttled client); "QuickXplain explanations over-constrained problems"; 2026-12-04; kept doi:10.1007/s10462-022-10149-w (read in full)
Literature queries: OpenAlex; "finite-length Markov processes with constraints"; 2026-12-04; kept none (IJCAI 2011 paper has no open copy)
Literature queries: OpenAlex; "Markov constraints steerable generation Markov sequences"; 2026-12-04; kept doi:10.1007/s10601-010-9101-4 (read in full); doi:10.1609/aaai.v28i1.9126 not read (publisher bot check, not bypassed)
Literature queries: OpenAlex; "concept album musical coherence recurring themes" (is_oa); 2026-12-04; kept doi:10.14746/ism.2021.21.4 (read)
Literature queries: OpenAlex; "leitmotif transformation computational generation" (is_oa); 2026-12-04; kept none
Literature queries: OpenAlex; "MAP-Elites music generation" (is_oa); 2026-12-04; kept doi:10.1109/tg.2020.3046133 (arXiv 2003.03377, read; used only in the Rejected table)
Literature queries: OpenAlex; "constraint programming music composition repetition structure" (is_oa, 2015-2026); 2026-12-04; kept doi:10.24963/ijcai.2025/1130 (read)

Open-access copies downloaded (gitignored, `C:/GIT/MidiGenesis/docs/lab/pdf/rp177/a/`, sha256 prefix):
pachet2011-markov-constraints.pdf 8428f35b, rodler2022-quickxplain.pdf d94fdd1e, ijcai2025-1130-cp-chords.pdf 3019213f,
ism2021-concept-albums.pdf 5e3186ef, arxiv-2003.03377.pdf 804113e3. Counted and red-team works were read from the
hash-verified cache in `docs/lab/paper/audit/manifest.json` (`C:/GIT/MidiGenesis/docs/lab/pdf/`) with `pdftotext`.

Dedup base: all 184 features of docs/lab/round6/ledger-proposal.json searched by keyword (tie, pattern, neighbo*,
annealing, refine, conflict, minimal, infeasible, relax, chord tone, contour, prechorus, chorus, arrival, development,
similarity, motif use, solver, tension, THEME) plus docs/lab/round6/round6-plan.md (prechorus, abstract melody,
conflict set, QuickXplain, VNS, similarity band: no hit). Scope and acceptance read in full for R6-008, 009, 010, 011,
012, 013, 014, 016, 017, 018, 019, 037, 053, 056, 091, 092, 095, 099, 100, 101, 102, 103, 104, 170, 175, 200, 201, 217.

Side finding for the lead (claims-code, not a direction): the songwriter guide given to Claude and Qwen says
DEVELOPMENT is "recorded but not generated" (`src/orchestration/prompt_kit.cpp:201`), while the compiler develops
every second theme statement since MG-637 (`src/mgl/compiler.cpp:464`) and `src/mgl/coverage.cpp:137` lists it as
compiled. The guide steers models away from the only development device MGL has. Small chore; folded into A-06.

## A-01 Tied-pattern constraints in the melody solver: repeats and transposed repeats as hard constraints

- Theme: A
- Novelty: Round 6 detects repetition and development after the fact (R6-016, R6-019, R6-099) and caps recurrence
  (R6-012); no feature lets a generator guarantee planned repetition inside a constraint-satisfying line. The
  MG-222 solver family has backward arc consistency, exact DP, uniform sampling and beam search, but only over
  neighbour (chain) constraints, so "bar 3 repeats bar 1 a fourth higher while every strong beat stays a chord tone
  and the phrase cadences" cannot be stated. MorpheuS fixes repeated-pattern pitches as hard constraints (only the
  first occurrence is a free variable); Pachet and Roy show that such non-local constraints break the Bellman
  property that chain DP relies on, so they need search with propagation. In the read literature this is done
  offline in research systems; it is not offered as an agent-facing tool.
- Sources:
  - doi:10.1109/taffc.2017.2737984 | p.1 abstract; p.7 section 5.4 "Hard constraints" (only the original occurrence's pitches are decided) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1812.04832.pdf | counted | "hard constraining long-term structure through the detected patterns"
  - doi:10.1007/s10601-010-9101-4 | p.5 section 1.3 "Controlling Markov chain generation" (non-local constraints violate the Markov/Bellman assumption; combinatorial search required) | C:/GIT/MidiGenesis/docs/lab/pdf/rp177/a/pachet2011-markov-constraints.pdf | open | "imposing that the first and last elements are equal obviously violates the Markovian hypothesis"
  - arxiv:2209.00182 | p.1 section 1 (long-term repetition does not emerge by itself; pasting phrases into a template cannot reproduce real songs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted | "long-term repetition structure, does not seem to emerge automatically"
  - doi:10.24963/ijcai.2025/1130 | p.1 section 1 (a CP model guarantees the rules in every solution) | C:/GIT/MidiGenesis/docs/lab/pdf/rp177/a/ijcai2025-1130-cp-chords.pdf | open
- Code gap: `include/midigenesis/generators/melody_search.h:29` (a1ce75bd) - MelodyProblem holds only per-slot
  domains, a leap limit and a repeat flag; there is no way to declare that slot j equals slot i plus a transposition.
- Code gap: `src/generators/melody_search.cpp:81` (a1ce75bd) - transitionOk checks only slot i against slot i+1;
  backwardReach, suffixCounts and solveMinCost all assume this chain structure.
- Change: add `ties` to MelodyProblem: a list of (source slot range, target slot start, transposition in scale
  steps or semitones, optional rhythm-equal flag). Solve by variable elimination (tied slots become views of their
  source, as MorpheuS does) plus forward checking of every constraint on the views; keep DP and uniform sampling for
  tie-free problems and fall back to the existing forward-checking solver when ties exist. Add a catalog strategy
  `search_tied_sentence` (basic idea, its transposed repeat, continuation, cadence) and an optional `repeat` array
  on the MCP `melody.constrained` tool (`src/mcp/melody_tools.cpp`).
- Acceptance test: `core.r7_melody_ties`: on 200 seeded problems with planted tie sets, 100% of returned lines
  satisfy every tie and every slot/transition constraint (checked by `satisfies` extended with ties); on 300 small
  problems (n <= 8 slots, domains <= 5) the feasible/infeasible verdict agrees with brute-force enumeration in 100%
  of cases; `search_tied_sentence` output is byte-identical per seed, and the existing exact-recurrence detector
  (`score.motifs`) finds the planned repeat in 100% of 100 seeds versus a stated chance rate on the untied
  `beam_search_melody` baseline; existing strategy hashes unchanged.
- Size: M (parts: tie model, views and satisfies/feasible with ties, 2 h; catalog strategy, MCP field and tests, 1 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-016, R6-019, R6-099, R6-012, R6-200 -> new (they detect or cap repetition, or place
  boundary tones; none adds generation-time repeat constraints to a solver)
- Constraints: C1 ok (exact search, no model); C2 ok (no provider; MCP tool field only); C3 ok (src/generators stays
  Qt- and network-free); C4 ok (offline); C5 ok (ties refer to the plan's own material, never a template piece);
  C6 ok (fully agent-completable)
- Risks: ties without development give literal repetition, which MorpheuS was criticised for (see A-03 risk); node
  budget may be hit on wide domains (report `search.budget_exhausted`, never a silent relaxation).

## A-02 Minimal conflict sets for infeasible musical constraint requests (QuickXplain over engine constraints)

- Theme: A
- Novelty: When Claude or Qwen calls `melody.constrained` (or an engine) with a register, leap limit, chord-tone rule,
  end pitch class and bar count that cannot hold together, the reply today is one string ("no melody satisfies the
  constraints: ..."), so the model can only guess what to relax. Round 6 improves MGL diagnostics (R6-169, R6-170,
  R6-175) and objective conflicts between ranking metrics (R6-010), but none explains infeasibility of a musical
  constraint set. QuickXplain returns an irreducible conflicting subset with few feasibility checks; the read
  StruSpec study found that localized counterexamples raised LLM repair success on music programs, while a red-team
  study found little difference between feedback forms on other planning tasks, so the effect must be measured,
  not assumed. Not found as a feature of any read music tool.
- Sources:
  - doi:10.1007/s10462-022-10149-w | p.1 abstract; section 4 "Brief review and simple explanation of QX" (PDF p.8) | C:/GIT/MidiGenesis/docs/lab/pdf/rp177/a/rodler2022-quickxplain.pdf | open | "an irreducible subset with a particular (monotone) property"
  - doi:10.31224/7995 | p.1 abstract; Table 4 (PDF p.9) and repair-effect results (PDF p.11) | C:/GIT/MidiGenesis/docs/lab/pdf/ding2026-engrxiv-struspec.pdf | counted | "localized counterexamples improved strict repair success by 10.83 percentage points"
  - arxiv:2402.08115 | p.9 section 5.2 "Critique consideration" and Table 1 (binary vs first-error vs all-errors feedback) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2402.08115.pdf | red-team | "very little difference between these three conditions"
- Code gap: `src/generators/melody_search.cpp:19` (a1ce75bd) - every solver reports infeasibility through one
  `search.infeasible` message with no constraint identities.
- Code gap: `src/mcp/melody_tools.cpp:203` (a1ce75bd) - `melody.constrained` forwards that error unchanged; the
  caller learns neither which of register, max_leap, chord_tones_on_strong_beats, end_pitch_class or bars conflict
  nor a minimal relaxation.
- Change: name every constraint of a MelodyProblem/SearchConstraints request (per-slot anchors, register bounds,
  leap limit, repeat rule, strong-beat chord tones, cadence target, forward-check rules, and A-01 ties when present);
  on infeasibility run QuickXplain with the existing `feasible` oracle (and the forward-checking solver for
  history rules) to return `conflict: [{id, json_pointer, value}]` plus the smallest single-constraint relaxations
  that restore feasibility (for each member of the conflict, the nearest value that makes the rest feasible). Same
  JSON on the MCP tool, the studio CLI and the in-app tool loop; never applied automatically.
- Acceptance test: `core.r7_conflict_set`: on 150 planted infeasible problems, 100% of returned sets are infeasible
  and every drop-one subset is feasible (irreducible); where the planted conflict is the unique minimal one the
  returned set equals it in 100%; each suggested relaxation, when applied alone, yields a feasible problem (100%);
  wall time < 1 s per problem with <= 64 constraints; feasible problems return no conflict field (golden unchanged).
  Secondary, mechanism only (not a model claim): with the frozen scripted mock repairer of R6-032, one-turn repair
  on the same set is reported for conflict-set vs plain-error arms with its interval, null allowed.
- Size: M (parts: constraint naming and QX over the oracle, 2 h; MCP/CLI JSON fields and tests, 1 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-010, R6-017, R6-169, R6-170, R6-175 -> new (R6-010 is objective conflict in ranking, R6-017
  brief-vs-plan conflicts, R6-170/175 MGL text diagnostics; none computes a minimal infeasible constraint subset)
- Constraints: C1 ok (no model); C2 ok (tool output only); C3 ok (explanation in src/generators, JSON in src/mcp,
  no Qt or network in core); C4 ok; C5 ok; C6 ok
- Risks: red-team evidence (Stechly et al.) says richer feedback may not beat binary feedback; the primary claim is
  therefore the mechanical correctness of the explanation, and any repair benefit is a separate measured result.

## A-03 Pattern-preserving variable neighbourhood search toward a declared tension curve

- Theme: A
- Novelty: MG-280 local refinement offers hill climbing, bounded beam, simulated annealing and Pareto acceptance over
  random catalog mutations in a region; nothing searches pitch assignments with systematic neighbourhood change, and
  no move set keeps tied occurrences consistent. R6-013 realises TENSION at compile time (density, register,
  dynamics, tension tones); it does not optimise pitches against the declared curve after compilation. MorpheuS
  combines VNS (change1, swap, changeSlice), first-descent moves, perturbation and fixed-pattern variables to fit a
  tension profile; Herremans and Sorensen report VNS beating a GA on the same counterpoint objective. New to the
  plan; known in literature but not as an agent-callable refinement over a project's own material.
- Sources:
  - doi:10.1109/taffc.2017.2737984 | p.7 sections 5.4 and 6.1 (move types, first descent, backtrack 4 slices); p.9 Fig. 8-9 (objective over moves) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1812.04832.pdf | counted
  - doi:10.1016/j.eswa.2013.05.071 | p.9 section 4 (VNS vs GA, 100 paired runs, p = 0.016 and 5.4e-15) | C:/GIT/MidiGenesis/docs/lab/pdf/c03-t031/author_preprint_cp5.pdf | counted | "VNS is able to find a better solution than the GA"
  - bhandari2024-motifs-W4395093993 | p.4 section 2 "Symbolic Methods" (MorpheuS limits: patterns repeat without development, no structure evaluation) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2403.07995.pdf | red-team | "Morpheus is restricted in developing motifs, primarily repeating patterns"
- Code gap: `src/evolution/local_refinement.cpp:56` (a1ce75bd) - refine() draws random catalog mutations; the four
  methods (line 33 onward) have no neighbourhood structures, no neighbourhood switching and no tie preservation.
- Code gap: `src/generators/song.cpp:278` (a1ce75bd) - TENSION is applied once per section by applyTension; no step
  checks or improves the realised curve against the declared one.
- Change: add `RefinementMethod::Vns` with three neighbourhoods (change1, swap, slice) applied in first-descent order
  over pitch only (onsets and durations frozen), a seeded perturbation on local optima and a move filter that
  rewrites every tied occurrence together (motifId / A-01 ties), and an objective = distance between the realised
  tension curve and the section TENSION targets plus hard guards (key, register, strong-beat chord tones). Expose
  through the existing `evolve.refine` MCP tool and `studio lab` (R6-011) as method `vns`.
- Acceptance test: `core.r7_refine_vns`: on the frozen R6-004 song set (or MGL test songs where it is absent), over
  10 seeds, (a) onsets, durations and all non-pitch fields are byte-identical before/after (100%); (b) every tied
  occurrence stays an exact or declared-transposed copy (100%); (c) the tension-curve fit used as the objective
  improves over the compiled song in >= 80% of song-seeds; (d) at a matched evaluation budget VNS reaches a better
  objective than `hill_climb` in a paired sign test (reported with its p, null allowed); (e) the held-out R6-013
  correlation measure is reported separately and never used as the objective; deterministic per seed.
- Size: L (parts: VNS method with tie-aware neighbourhoods, 3 h; tension objective, exposure and paired test, 2 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-013, R6-037, R6-092, R6-200 -> new (R6-013 realises at compile time; R6-037 re-realises a
  located span with a new seed; R6-092 stop rules; none adds a neighbourhood search over pitches with ties)
- Constraints: C1 ok (metaheuristic, no model); C2 ok; C3 ok (src/evolution and src/analysis stay Qt/network-free);
  C4 ok; C5 ok (project material only; MorpheuS's use of a template piece is not adopted); C6 ok
- Risks: optimising a tension proxy can overfit the proxy (keep the evaluation measure held out); pitch-only search
  repeats patterns without developing them (pair with A-06); tonal tension is one of several tension cues.

## A-04 Harmony-relative abstract melody for themes: chord/colour/approach/scale categories realised by the solver

- Theme: A
- Novelty: MGL themes are absolute pitches (MOTIF D5 F5) or absolute start plus semitone steps (INTERVALS), and the
  guide tells models that a THEME "loops verbatim at a fixed pitch and does not follow chord changes"; R6-053 notes
  FOLLOW HARMONY appears in 0 of 183 recorded plans. Keller and Morrison write melodies as category terminals
  (chord, colour, approach, scale, arbitrary, rest) with durations and fill pitches per chord, so one abstract line
  fits any progression; Pachet and Roy report that a harmonic plan followed by a constraint realisation is what made
  harmonisation tractable. The constraint-count study shows LLM joint satisfaction collapsing as constraints add up
  and only per-constraint reliability helping: moving chord fit, leap and register from the model to the solver
  raises that reliability. No Round 6 feature changes the theme notation; no read tool offers this as an LLM-facing
  plan language.
- Sources:
  - doi:10.5281/zenodo.849479 | p.4 sections X-XI (terminal set C, L, A, H, S, X, R; per-chord realisation; approach tone forces a following chord tone) | C:/GIT/MidiGenesis/docs/lab/pdf/doi_10.5281_zenodo.849479.pdf | counted | "Approach tones currently force the following tone to be a chord tone"
  - doi:10.1023/a:1009897225381 | p.8 section 2.3 "Problem Structuring" (harmonisation plan, then a simple constraint realisation) | C:/GIT/MidiGenesis/docs/lab/pdf/doi_10.1023_A_1009897225381.pdf | counted | "This plan represents the harmonic intention of the piece"
  - arxiv:2608.12426 | p.1 abstract; p.2 findings 1-3 (all-k success 5.7% at k=8; planning does not move the threshold) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2608.12426.pdf | counted | "Only raising the per-constraint pass rate helps."
  - doi:10.31224/7995 | p.1 abstract (symbolic-first variant used 78.7% fewer model calls; a contract placed before generation lowered first-attempt satisfaction) | C:/GIT/MidiGenesis/docs/lab/pdf/ding2026-engrxiv-struspec.pdf | counted
- Code gap: `src/mgl/parser.cpp:20` (a1ce75bd) - theme items are MOTIF, RHYTHM, DEVELOPMENT, INTERVALS and TRANSFORM;
  MOTIF accepts only pitch names or R (line 968).
- Code gap: `src/orchestration/prompt_kit.cpp:205` (a1ce75bd) - the songwriter guide has to warn that a written
  THEME ignores chord changes and must match the loop length.
- Change: add a theme item `DEGREES` (name open) whose tokens are category letters with optional direction and
  size hints (C, L, A, S, X, R; `+`/`-` contour; `^`/`v` leap) aligned with RHYTHM; the compiler realises each
  statement against the sounding chords with the MG-222 solver (categories become per-slot domains; approach tones
  constrain the next slot; register and leap limits from the track), deterministic per seed; the decompiler can
  emit DEGREES from realised notes; lint flags categories that are impossible over a chord (no colour tone
  defined); the guide and examples teach it alongside MOTIF.
- Acceptance test: `core.r7_mgl_degrees`: parse-format round trip on a corpus of 50 DEGREES themes (100%); over 200
  seeded realisations on 20 frozen progressions, 100% of C slots sound chord tones, 100% of A slots resolve to a
  chord tone on the next note, 0 leaps beyond the track limit; the same DEGREES theme over two different
  progressions gives chord fit >= 0.9 on both while the equivalent MOTIF theme (realised once and looped) is
  reported for comparison; existing MOTIF/INTERVALS documents compile to unchanged hashes.
- Size: L (parts: grammar, schema, format and coverage rows, 3 h; compiler realisation through the solver and
  decompile, 3 h; lint, guide and examples, 1 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-053, R6-166, R6-170, R6-171, R6-013 -> new (grammar export, fix-its and versioning of the
  existing language; none adds a harmony-relative theme notation)
- Constraints: C1 ok (rule-based categories, no model); C2 ok (Claude/Qwen keep writing MGL through existing paths);
  C3 ok (parser/compiler/generators Qt-free); C4 ok; C5 ok (categories carry no melody material); C6 ok (MGL
  version bump per R6-171 rules)
- Risks: StruSpec found that adding structure before generation can lower first-attempt satisfaction, so the
  notation must be optional and measured (E-style A/B on mock plans first); colour-tone tables are style-dependent.

## A-05 Telos-aware form cycles: prechorus build without tonic closure, tonic arrival on the chorus downbeat

- Theme: A
- Novelty: The offline song engine closes every section that is not typed `build` or `rise` with an authentic
  cadence, and `prechorus1` resolves to type `prechorus`, so the Pop preset's prechorus resolves to I before the
  chorus begins; the chorus's first chord is unconstrained. Nobile shows that in verse-prechorus-chorus form the
  structural cadence lands at the start of the chorus (T in verse, PD to D in prechorus, arrival on I at the chorus
  downbeat); Dai et al. measure V as the more common phrase ending inside sections and I at section ends; Temperley
  shows sectional cadences are optional (59% of 200 rock songs) and often plagal, so the rule is a form option, not
  a universal. R6-013 realises declared CADENCE targets at ends and R6-217/R6-014 check cadences at ends; no feature
  plans a cross-boundary goal at a section start.
- Sources:
  - doi:10.30535/mto.28.3.8 | p.2 paragraphs [0.1] and [1.1] (tonic in verse, pre-dominant to dominant in prechorus, cadence at chorus onset) | C:/GIT/MidiGenesis/docs/lab/pdf/mto-nobile2022-teleology.pdf | counted | "a cadential arrival on tonic at the beginning of the chorus"
  - arxiv:2010.07518 | p.6 section on harmony by position (Fig. 6; V-I transition 0.94 at section ends vs 0.47 elsewhere) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.07518.pdf | counted | "the V is a more common ending within a section"
  - doi:10.30535/mto.17.1.8 | pp.4-5 paragraph [2.9] and Table 4 (118 of 200 songs have sectional cadences; V-I 32%, IV-I 18.5%) | C:/GIT/MidiGenesis/docs/lab/pdf/mto-temperley2011-cadential-iv.pdf | counted | "Out of the 200 songs in the list, 118 have cadences"
- Code gap: `src/generators/song.cpp:183` (a1ce75bd) - endCadence is Half only for `build`/`rise`; every other
  non-final section, including `prechorus`, gets Authentic; nothing constrains the first chord of the next section.
- Code gap: `src/generators/rhythm_arrangement.cpp:533` (a1ce75bd) - energyFor has no `prechorus` entry, so a
  prechorus gets the 0.5 default (same as a verse) instead of a build level.
- Change: introduce section form functions (initiation, buildup, arrival, plateau, closing) derived from section
  types (prechorus/build/rise = buildup, chorus after a buildup = arrival) and a per-form option
  `telos: chorus_onset|chorus_end|none`. With `chorus_onset`: a buildup section ends off-tonic on V or IV (style
  table from the preset; Temperley's plagal option for rock), the next section's first chord is I, the energy and
  register of the arrival section start above the buildup's; the MGL compiler and the LLM guide expose the same
  option (`FORM TELOS chorus_onset`), and the songwriter guide replaces "Use one 4-bar harmony loop per section type" with the
  telos rule for prechorus forms. Opt-in mode (`--engine-mode telos`) so existing hashes stay; making it the Pop
  default is a separate placement decision.
- Acceptance test: `core.r7_telos_cycle`: on all presets with a prechorus, 30 seeds each, with telos on: 100% of
  buildup sections end on a non-tonic chord from the style table, 100% of following arrival sections start on I, and
  the arrival section's mean energy and top-voice register exceed the buildup's; with telos off, hashes are
  unchanged; a checker reading the realised notes (R6-217 labeller when available, else the chord map) reports the
  cross-boundary arrival and is reported separately from the engine rule.
- Size: M (parts: form functions, cadence and first-chord rule and energy entry in the song engine, 2 h; MGL option,
  guide text and tests, 1 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-013, R6-014, R6-200, R6-201, R6-217 -> new (they realise or check cadences at section ends and
  shape fills; none plans the cross-boundary tonic arrival at a section start)
- Constraints: C1 ok; C2 ok; C3 ok (src/generators and src/mgl Qt/network-free); C4 ok; C5 ok (a formal convention,
  no song material); C6 ok
- Risks: Nobile also describes anti-telos choruses and Temperley shows 41% of songs without sectional cadences, so a
  fixed rule would flatten styles; keep it per form and preset; R6-014/E17 held-out seam measures must not be called
  by the engine (same rule as R6-200).

## A-06 Similarity-banded motif development plans across sections and album tracks

- Theme: A
- Novelty: MGL DEVELOPMENT applies one transform to every second statement (MG-637) and the album bible stores motifs
  without saying which track uses which motif, where, or how far it is transformed. Round 6 measures afterwards
  (R6-016 development types, R6-099 album motif map with a chance baseline, R6-102 duplicate guard with
  intended-reuse masking) and R6-103/104 give the bible to each track's loop as context, but no feature plans the
  development. The read survey asks for a generator that knows how similar each phrase is to the motif and refines
  it; Theme Transformer and LLM studies show models copy or mistime themes; concept albums are unified by
  leitmotifs spread across songs. A plan with target similarity bands per occurrence, realised by choosing among
  the existing transforms and checked by the detector library, is new to the plan and not found implemented in the
  read literature.
- Sources:
  - bhandari2024-motifs-W4395093993 | p.13 section 5 "Mastering Advanced Compositional Techniques" (similarity-conscious generator that can go back and refine) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2403.07995.pdf | red-team | "struggle with nuanced variations"
  - doi:10.1109/tmm.2022.3161851 | p.8 section VII, discussion of Table III (theme gap; the model mistimes theme reuse) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2111.04093.pdf | counted | "difficulty learning the timing to reuse a theme"
  - zhou2024-can-W4401306660 | p.2 section 1, Figure 1 discussion (models copy the motif or miss form AB) | C:/GIT/MidiGenesis/docs/lab/pdf/2407.21531.pdf | red-team | "merely replicates the provided motif, adding no new elements"
  - doi:10.14746/ism.2021.21.4 | p.5 (journal p.61) on thematic concept albums (recurring musical elements across songs) | C:/GIT/MidiGenesis/docs/lab/pdf/rp177/a/ism2021-concept-albums.pdf | open | "leitmotifs or other kinds of recurring musical elements"
- Code gap: `src/mgl/compiler.cpp:464` (a1ce75bd) - DEVELOPMENT develops every second statement with one fixed
  transform; no per-section choice, no similarity target.
- Code gap: `include/midigenesis/composer/album.h:70` (a1ce75bd) - Track has key, tempo, energy and slot but no motif
  use plan; Motif (line 42) is only a name and an MGL body.
- Code gap: `src/orchestration/prompt_kit.cpp:201` (a1ce75bd) - the model guide says DEVELOPMENT is not generated.
- Change: (1) MGL `DEVELOP <theme> IN <section> AS <transform|auto> SIMILARITY lo..hi` (several per theme): the
  compiler picks, per statement, the transform chain from the existing motif_transforms catalogue whose result falls
  inside the band under one frozen similarity measure from the shared detector library, seeded and deterministic,
  and reports `declared_not_realised` when no chain fits; (2) album bible `motif_plan`: per track, which bible motif
  appears in which section with which band, compiled into each track's MGL plan when the album loop writes it;
  (3) fix the guide text and add one example.
- Acceptance test: `core.r7_develop_bands` and `core.r7_album_motif_plan`: on 40 frozen plans x 5 seeds, >= 90% of
  planned occurrences realise inside their band under the frozen measure, every miss is reported as
  `declared_not_realised` (0 silent misses); the current every-second-statement DEVELOPMENT, measured on the same
  plans, is reported as the baseline band hit rate; on planned albums the R6-099 motif map (when merged; else the
  existing motif search) finds the planned motif in >= 90% of planned (track, section) cells and the planned type in
  >= 80%; `governance` check that the guide no longer calls DEVELOPMENT "not generated"; old documents keep hashes.
- Size: L (parts: MGL DEVELOP syntax and band realisation, 3 h; album motif_plan schema and compile into track
  plans, 2 h; guide fix, example and tests, 1 h)
- Placement: Round 7 backlog proposal
- Dedup: inspected R6-016, R6-018, R6-099, R6-102, R6-103, R6-104 -> new (detectors, planted transforms, maps and
  loops consume or measure development; none plans occurrence-level development with target similarity)
- Constraints: C1 ok (choice among symbolic transforms); C2 ok; C3 ok (mgl, generators, composer core parts stay
  Qt/network-free); C4 ok; C5 ok (only the project's own bible motifs); C6 ok
- Risks: the similarity measure used to pick transforms must differ from the one used to evaluate (or the result is
  circular; freeze both before running); bands may be unattainable for very short motifs (reported, not forced).

## Rejected candidates
| Title | Source | Failed check | Note |
|---|---|---|---|
| Constrained (feasible-infeasible) MAP-Elites "variation map" for section alternatives | arxiv:1504.04909; doi:10.1109/tg.2020.3046133 (arXiv 2003.03377, read) | duplicate | Novelty archive, QD grid and deterministic crowding already exist (`src/evolution/diversity_search.cpp`, MG-279); R6-011 exposes QD search and R6-095 keeps a diversity archive; a second population for infeasible elites alone is an extension, not a direction |
| Multi-objective (Pareto) melody harmonisation search | doi:10.5281/zenodo.849964; doi:10.1007/s11047-018-9685-y | duplicate | Pareto acceptance exists in MG-280 local refinement; R6-010 adds conflict diagnostic and Chebyshev ranking |
| Tension-conditioned dual-level beam search | arxiv:2511.19342 | C1 | requires a trained transformer; the search idea without a model is taken up in A-03 |
| Theme-conditioned or cascaded whole-song generation | doi:10.1109/tmm.2022.3161851; arxiv:2405.09901 | C1 | trained models; plan-then-generate already is the MGL compile path; the symbolic part (planned theme reuse) is A-06 |
| Max-order Markov constraint against copying during generation | doi:10.1609/aaai.v28i1.9126 | FR-004 (not read) | publisher bot check, not bypassed; post-hoc screens R6-008 and R6-102 cover the observable today |
| Phrase-level repetition labels (AABA per section) as a plan field | arxiv:2209.00182; arxiv:2010.07518 | duplicate | MGL PHRASE blocks with motif references and TRANSFORM already express labels; R6-016 and R6-099 detect occurrences |
| Film "clause" theme type for phrase_architecture | doi:10.30535/mto.22.1.3 | novelty (polish) | one more catalogue structure beside the eight in `src/generators/phrase_architecture.cpp`; not a new direction |
| Album-wide tonal plan solved as a CP model (Harmoniser layer 1) | doi:10.24963/ijcai.2025/1130 | duplicate | R6-100 album relation plan and R6-101 sequencing with an exact baseline cover key and tempo relations between tracks |
| Unary-constraint neural sampling (Anticipation-RNN, rule-guided diffusion) | red-team C03-R1 entries doi:10.1007/s00521-018-3868-4, arxiv:2402.14285 (not opened by this agent) | C1 | trained models; exact unary constraints are already met by the MG-222 solvers |
