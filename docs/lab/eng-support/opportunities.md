# RP-177 engineering opportunities: merged, deduplicated and ranked directions

Feature: RP-177 (research, doc-only; specs/rp-177-engineering-opportunities). Lead merge of the four theme files
docs/lab/eng-support/opportunities-a.md, -b.md, -c.md and -d.md (T008-T013), 2026-12-04.

Tree read by the lead: 8bcfcbb1 (research/paper worktree HEAD). `git diff --stat 8bd65cb9 8bcfcbb1 -- src include` is
empty, and the theme agents read a1ce75bd (A), 9299b8e3 (B, D) and 8bd65cb9 (C) with src/ and include/ identical to
8bd65cb9, so every code reference below resolves to the same line at 8bcfcbb1.

## Summary

- Ranked new directions: 26 (25 from the theme files, 1 promoted from the RP-176 re-read notes); placement: 25 backlog
  proposals (first raised for Round 7), 1 owner decision (OPP-24). Strengthens Round 6: 5 rows (1 theme entry, C-08 to R6-219, and 4
  RP-176 notes). Rejected: 32 theme candidates carried over (A 9, B 7, C 9, D 7; failed checks: duplicate 15, C1 9,
  C6 4, C2 1, C4 1, not read 1, novelty 1), 37 RP-176 notes.
- RP-176 re-read notes (60 distinct, 20 audit files): 1 promoted to its own entry (OPP-14, from C08-1), 22 merged as
  pointers into ranked entries, 37 rejected (29 duplicate of Round 6 or of existing features, 1 already implemented, 4
  single-source, 2 with no code gap located, 1 research-method rule; see the triage table).
- Already handed to engineering as chores and not re-proposed: 3 parts (wizard sliders, calibration twins,
  prompt-kit DEVELOPMENT text).
- Engineering handoff: top 8 by score (OPP-01..OPP-08), one task brief each.
- Constraint review (T010): every ranked entry states C1-C6 ok; the lead re-read each proposed change against C1-C6
  and found no violation; rejected candidates keep their failed check.

## Method

- Inputs read: the four theme files (each passed `check_opportunities.py --theme`); the RP-176 re-read summary
  (section Handed to RP-177 of docs/lab/paper/archive/reread-audit/reread-summary.md) and the `engineering_opportunities` arrays of
  all 20 files docs/lab/paper/archive/reread-audit/reread-C01.json .. reread-C20.json (absent when the theme agents ran, present at
  merge time); docs/lab/round6/ledger-proposal.json (184 features) and docs/lab/engineering/rounds/round6/round6-plan.md
  for dedup; the cached full texts listed in docs/lab/paper/archive/reread-audit/manifest.json for the lead's own source checks.
  No new download and no scholarly API query was made by the lead.
- Rule for read: a source counts only when its full text was opened (hash-verified cache or the gitignored
  open-access copies under docs/lab/pdf/); an RP-176 note is a pointer and counts only through the work it
  re-read. Merged RP-176 notes are therefore recorded as Lead notes, not as extra source lines, except where the
  lead read the work itself (OPP-14).
- Cross-theme merge: candidates were merged when they require the same observable change. A-02 and D-02 share a
  method (QuickXplain-style conflict search) but test different observables (an infeasible solver request versus a
  collapsed set of variants), so both stay, with one shared implementation noted.
- Quotes: at most one quote per source in this file (later repeats of a source keep the locator and drop the quote);
  every quote is verbatim and under 15 words.
- Dedup rule (FR-005, Clarification 1): a candidate is a duplicate when a Round 6 feature's title, files or acceptance
  already require the same observable change; sharing a subsystem is not coverage. The lead re-ran a keyword search
  over name, scope, acceptance and files of all 184 features for every merged direction. Zero hits for:
  idempotency or operation keys (only R6-168 formatter idempotence, R6-251), prompt-cache breakpoints, cascade,
  obligation or constraint load, per-outcome or approved-candidate cost, authorship, sonification or accessibility,
  sliders or complexity, over-constraint, conflict set, QuickXplain or infeasibility, meta events or default key.
  Nearest features read in full by the lead: R6-002, 003, 007, 009, 010, 011, 017, 023, 027, 028, 029, 037, 044, 045,
  047, 049, 056, 061, 065, 077, 079, 092, 094, 095, 097, 105, 117, 159, 170, 175, 209, 216, 219, 225.
- Ranking rubric (plan, fixed before scoring): five criteria scored 0-3, weighted evidence strength 0.30, novelty
  0.20, user value 0.20, feasibility 0.15, testability 0.15 (total out of 3.00). Anchors: evidence 1 = two read
  sources, indirect; 2 = at least two read with at least one direct empirical result; 3 = at least three read
  including a counted or red-team work with a direct result. Novelty 1 = small extension of Round 6; 2 = new to the
  plan, known in the literature; 3 = new to the plan and not found as an implemented tool in the read literature.
  User value 1 = developer or operator only; 2 = measurably improves song or album output or reliability; 3 =
  addresses a paper limitation or red-team finding directly. Feasibility 1 = L needing more than three parts; 2 = M,
  or L in at most three parts; 3 = S or M on existing seams. Testability 2 = offline test with a threshold; 3 =
  offline deterministic test with a threshold and a fixture. Order: weighted total descending; ties by evidence
  strength, then smaller size, then direction id (theme id).
- Placement: backlog proposal (first raised for Round 7) unless a product-scope choice is needed (owner decision); nothing here was a
  Round 6 change.

## Ranked directions

## OPP-01 Minimal conflict sets for infeasible musical constraint requests (QuickXplain over engine constraints)

- Theme: A
- Novelty: When Claude or Qwen calls `melody.constrained` (or an engine) with a register, leap limit, chord-tone rule,
  end pitch class and bar count that cannot hold together, the reply today is one string ("no melody satisfies the
  constraints: ..."), so the model can only guess what to relax. Round 6 improved MGL diagnostics (R6-169, R6-170,
  R6-175) and objective conflicts between ranking metrics (R6-010), but none explains infeasibility of a musical
  constraint set. QuickXplain returns an irreducible conflicting subset with few feasibility checks; the read
  StruSpec study found that localized counterexamples raised LLM repair success on music programs, while a red-team
  study found little difference between feedback forms on other planning tasks, so the effect must be measured,
  not assumed. Not found as a feature of any read music tool.
- Sources:
  - doi:10.1007/s10462-022-10149-w | p.1 abstract; section 4 "Brief review and simple explanation of QX" (PDF p.8) | C:/GIT/MidiGenesis/docs/lab/pdf/rodler2022-quickxplain.pdf | open | "an irreducible subset with a particular (monotone) property"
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
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-010, R6-017, R6-169, R6-170, R6-175 -> new (R6-010 is objective conflict in ranking, R6-017
  brief-vs-plan conflicts, R6-170/175 MGL text diagnostics; none computes a minimal infeasible constraint subset)
- Constraints: C1 ok (no model); C2 ok (tool output only); C3 ok (explanation in src/generators, JSON in src/mcp,
  no Qt or network in core); C4 ok; C5 ok; C6 ok
- Risks: red-team evidence (Stechly et al.) says richer feedback may not beat binary feedback; the primary claim is
  therefore the mechanical correctness of the explanation, and any repair benefit is a separate measured result.
- From: A-02 (theme A); RP-176 notes C02-0, C03-0, C05-1, C06-1 merged
- Score: 3.00 of 3.00 (evidence 3, novelty 3, user value 3, feasibility 3, testability 3). Evidence: four read works incl. counted StruSpec with a measured repair effect and a red-team study. Novelty: no Round 6 feature or read music tool explains infeasibility of a musical constraint set. User value: answers the red-team point on feedback form with a measured mechanism and helps every LLM repair turn. Feasibility: M on the existing feasible oracle and MCP tool. Testability: planted infeasible fixtures, brute-force oracle, thresholds.
- Lead notes: RP-176 C02-0, C05-1 and C06-1 (typed, localized counterexamples with a preservation check; doi:10.31224/7995 Sec 3.5 and Sec 6.2) and C03-0 (hard versus soft rule labels; doi:10.1016/j.eswa.2013.05.071 Sec 3) are merged here: the conflict JSON labels each named constraint hard or soft. MGL text diagnostics stay with R6-170 and R6-175. OPP-13 reuses this conflict-search core.

## OPP-02 Harmony-relative abstract melody for themes: chord/colour/approach/scale categories realised by the solver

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
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-053, R6-166, R6-170, R6-171, R6-013 -> new (grammar export, fix-its and versioning of the
  existing language; none adds a harmony-relative theme notation)
- Constraints: C1 ok (rule-based categories, no model); C2 ok (Claude/Qwen keep writing MGL through existing paths);
  C3 ok (parser/compiler/generators Qt-free); C4 ok; C5 ok (categories carry no melody material); C6 ok (MGL
  version bump per R6-171 rules)
- Risks: StruSpec found that adding structure before generation can lower first-attempt satisfaction, so the
  notation must be optional and measured (E-style A/B on mock plans first); colour-tone tables are style-dependent.
- From: A-04 (theme A)
- Score: 2.85 of 3.00 (evidence 3, novelty 3, user value 3, feasibility 2, testability 3). Evidence: four read works incl. counted CSE study with a direct collapse result. Novelty: no plan feature or read LLM-facing tool offers a harmony-relative theme notation. User value: FOLLOW HARMONY appears in 0 of 183 recorded plans and themes ignore chord changes. Feasibility: L in three parts. Testability: seeded realisations with 100% thresholds and round-trip corpus.

## OPP-03 Similarity-banded motif development plans across sections and album tracks

- Theme: A
- Novelty: MGL DEVELOPMENT applies one transform to every second statement (MG-637) and the album bible stores motifs
  without saying which track uses which motif, where, or how far it is transformed. Round 6 measured afterwards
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
  - doi:10.14746/ism.2021.21.4 | p.5 (journal p.61) on thematic concept albums (recurring musical elements across songs) | C:/GIT/MidiGenesis/docs/lab/pdf/ism2021-concept-albums.pdf | open | "leitmotifs or other kinds of recurring musical elements"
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
  (3) add one worked example (the guide-text fix is the handed chore, not re-proposed).
- Acceptance test: `core.r7_develop_bands` and `core.r7_album_motif_plan`: on 40 frozen plans x 5 seeds, >= 90% of
  planned occurrences realise inside their band under the frozen measure, every miss is reported as
  `declared_not_realised` (0 silent misses); the current every-second-statement DEVELOPMENT, measured on the same
  plans, is reported as the baseline band hit rate; on planned albums the R6-099 motif map (when merged; else the
  existing motif search) finds the planned motif in >= 90% of planned (track, section) cells and the planned type in
  >= 80%; the guide check added by chore/prompt-kit-keywords stays green; old documents keep hashes.
- Size: L (parts: MGL DEVELOP syntax and band realisation, 3 h; album motif_plan schema and compile into track
  plans, 2 h; example and tests, 1 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-016, R6-018, R6-099, R6-102, R6-103, R6-104 -> new (detectors, planted transforms, maps and
  loops consume or measure development; none plans occurrence-level development with target similarity)
- Constraints: C1 ok (choice among symbolic transforms); C2 ok; C3 ok (mgl, generators, composer core parts stay
  Qt/network-free); C4 ok; C5 ok (only the project's own bible motifs); C6 ok
- Risks: the similarity measure used to pick transforms must differ from the one used to evaluate (or the result is
  circular; freeze both before running); bands may be unattainable for very short motifs (reported, not forced).
- From: A-06 (theme A); RP-176 notes C02-2, C15-2 merged; guide-text part already a chore
- Score: 2.85 of 3.00 (evidence 3, novelty 3, user value 3, feasibility 2, testability 3). Evidence: four read works incl. two red-team works with direct observations. Novelty: development was only measured in Round 6; no read system plans it with similarity bands. User value: red-team finding that models copy or mistime motifs is addressed directly. Feasibility: L in three parts after the chore split. Testability: frozen plans x seeds with band hit rate thresholds.
- Lead notes: RP-176 C02-2 (named motif-development operations; doi:10.1007/978-3-031-90167-6_1 Sec 2.3) and C15-2 (theme recurrence on tagged themes; doi:10.1109/tmm.2022.3161851 Sec VII, already a source) are merged: realised occurrences carry their theme and transform tags, so the recurrence measure no longer reads 0 for MGL songs. The prompt-kit text fix is chore/prompt-kit-keywords.

## OPP-04 Measure-then-claim contract: role results state measurable claims that the product checks before showing "done"

- Theme: B
- Novelty: role results carry a free-text summary shown with a disclaimer, and critic diffs carry an `expected` effect
  that is only length-checked; nothing measures whether the claimed effect happened. Rodrigues et al. 2026 show that
  enforcing measure-then-claim cut silent failures from 14.1% to 3.2% and that the claim contract, not the feedback,
  caused it; Advani 2026 shows LLM judges cannot detect false success (AUROC <= 0.65) while state-based checks can.
  R6-159 marks unsupported statements in critique commentary by splitting free text; R6-045 checks requested form
  after a plan; R6-092 checks a finished autonomous loop against state. None gives role tasks a structured claim
  vocabulary that the ingester measures, nor reports claim precision per provider.
- Sources:
  - arxiv:2611.10063 | p.1 abstract (98% claimed completion, 14.1% silently wrong; measure-then-claim 3.2%, claim precision 64% to 96%; ablation attributes it to the claim contract) | C:/GIT/MidiGenesis/docs/lab/pdf/2611.10063.pdf | counted | "attributes the change to the claim contract rather than to the feedback"
  - arxiv:2606.09863 | p.1 abstract and section 1 (judges <= 0.65 AUROC; anchoring on confident closing language) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2606.09863.pdf | counted
  - arxiv:2503.13657 | p.2 Figure 1 taxonomy (3.1 premature termination, 3.2 no or incomplete verification) | C:/GIT/MidiGenesis/docs/lab/pdf/2503.13657.pdf | counted
- Code gap: `src/orchestration/result_ingestion.cpp:259` (9299b8e3) - the role result schema has summary, findings and
  patch only; no claim field.
- Code gap: `src/orchestration/prompt_kit.cpp:610` (9299b8e3) - the critic diff's `expected` effect is checked for
  presence and length, never measured after the change is applied.
- Code gap: `src/orchestration/genre_specialist.cpp:165` (9299b8e3) - an offline met/missed pattern already exists
  for genre targets and can be reused as the claim checker.
- Change: add an optional `claims` array to the role result and critic diff schemas, drawn from a closed vocabulary of
  measurable properties (per track and bar range: note count delta, chord-tone share, register span, density,
  stepwise share, tempo, metre, key, section bars; values as numbers with a direction or interval). The ingester
  applies the patch to a scratch copy, measures each claim with the existing analysis functions and labels it met,
  missed or unmeasurable; the proposal view shows each summary line with its claim status, a task is labelled
  "claimed, not met" instead of done when any claim is missed, and the audit records claim precision per provider and
  role. Free-text summaries without claims are labelled "no measurable claim".
- Acceptance test: offline with scripted mock role results: on a fixture set of 40 planted results (20 truthful, 20
  with one false claim such as "raised chord-tone share in bars 9-16" while the patch lowers it), the checker labels
  all 40 exactly as the answer key (0 false met, 0 false missed); unmeasurable claims are counted, never dropped; a
  result whose claims are all missed is never shown as done; claim precision per provider is computed from the audit
  and matches the fixture count. Optional non-blocking real arm: claim precision of stored Round 5 role results read
  through R6-220 (counts only).
- Size: L (parts: P1 claim vocabulary, schema fields and measurement on a scratch copy, <= 3 h; P2 proposal-view
  labels, task status and audit precision counters, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-045, R6-092, R6-158, R6-159, R6-161, R6-164 -> new (different observable: structured claims
  measured at ingestion and a task status, not statement-level support of commentary text; strengthens the R6-159
  guard but does not duplicate it)
- Constraints: C1 ok (no model; deterministic measurement); C2 ok (schema works for Claude and Qwen alike); C3 ok (measurement uses Qt-free analysis); C4 ok (no connection); C5 ok; C6 ok (scripted fixtures)
- Risks: the closed vocabulary may miss what roles actually intend (count unmeasurable claims and grow the
  vocabulary from them); strict schemas add tokens and may lower strict-tool compliance (watch R6-119 counts); models
  may learn to claim little; report claim coverage alongside precision.
- From: B-04 (theme B); RP-176 notes C01-2, C04-2, C05-0, C12-2 merged
- Score: 2.85 of 3.00 (evidence 3, novelty 3, user value 3, feasibility 2, testability 3). Evidence: three counted works with direct results, incl. a single-variable ablation. Novelty: structured measurable claims checked at ingestion were not in Round 6 or the read music works. User value: targets the LLM false-success finding the paper relies on. Feasibility: L in two parts. Testability: 40 planted results with an answer key.
- Lead notes: RP-176 C05-0 (measure-then-claim) and C12-2 (verify completion against workspace state) point at works already cited here; C01-2 (abstain with a trace; doi:10.48550/arxiv.2607.11334) becomes the task status claimed, not met with the failed claims listed; C04-2 (gate critic feedback on a deterministic verifier; arxiv:2402.08115) applies the same claim check to critic diffs. R6-092 (state re-check of a finished loop) and R6-159 (unsupported commentary marking) stay as they are.

## OPP-05 Held-out audit metrics withheld from every optimising loop, with a gap report

- Theme: C
- Novelty: today every registered metric is visible to any caller of evaluate.metrics and to the campaign composite, so the metrics that
  judge a loop are the ones it can optimise. The comparative benchmark already keeps primaries out of its fitness (precedent) but the
  product loops do not. Round 6 measured exploitation in one experiment (R6-051, E10) and audited tool schemas (R6-113) but no feature
  partitions metrics into optimisable and audit sets or reports the gap after each optimising run. Hidden tests are known in LLM coding
  benchmarks; applying them to music metrics in an AI composition loop was not found in the read music works.
- Sources:
  - arxiv:2510.20270 | Sec. 5 and Fig. 7 (hidden tests vs full access vs read-only) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.20270.pdf | counted | "Hiding tests from agents reduces cheating success rate to near zero"
  - arxiv:2610.03589 | Abstract; Sec. 5.1 (single-evaluator preference optimisation on MusicGen-small) | C:/GIT/MidiGenesis/docs/lab/pdf/2610.03589.pdf | red-team | "the targeted evaluator improves while other independent evaluators deteriorate"
  - doi:10.1007/s00521-018-3849-7 | Sec. 2.2.2, p. 4 (danger of custom metrics) | C:/GIT/MidiGenesis/docs/lab/pdf/yang-lerch2020.pdf | counted | "evaluating with a metric that is part of the system design"
  - arxiv:1511.01844 | Abstract; Sec. 3 (criteria largely independent) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1511.01844.pdf | counted
- Code gap: `src/mcp/evaluation_tools.cpp:270` (8bd65cb9) - evaluate.metrics returns every computeSymbolicMetrics value to any caller, role subsets included; `src/evolution/campaign.cpp:160` - campaigns optimise the composite over computeMetrics; precedent: `src/evolution/comparative_benchmark.cpp:704` keeps primaries out of the fitness
- Change: add an `exposure` field (`optimisable` / `audit`) to the R6-006 MetricCard and freeze an audit set by a seeded draw (at least
  one metric per family, none in the default composite weights or benchmark fitness), recorded with its hash. Loop-facing surfaces (role
  tool subsets of evaluate.metrics and evaluate.compare, critique prompt metric summaries, campaign and refine fitness, autonomous loop
  objectives) omit audit metrics and return `mcp.evaluate.withheld` with a count when asked by id; user-facing studio analyze and the
  GUI show everything. Every optimising run appends a gap report: change of the optimised objective vs the share of audit metrics that
  moved outside their seed-noise band in either direction.
- Acceptance test: offline ctest: (1) a governance census over every role subset and loop objective finds 0 audit ids reachable;
  (2) a scripted mock provider requesting an audit id gets `mcp.evaluate.withheld`, not `unknown_metric`; (3) `studio analyze` still lists
  as many metrics as the registry; (4) a campaign over 24 fixtures writes a gap report with all fields present and byte-identical on
  rerun; (5) the frozen audit set hash matches the recorded one.
- Size: L (parts: (a) card field, frozen audit set, MCP and role filtering, <= 3 h; (b) gap report in campaign, refine and autonomous
  loop, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-051, R6-012, R6-113, R6-006, R6-010 -> new (E10 measures exploitation once, R6-012 caps recurrence, R6-113 audits
  schemas and capability classes, R6-006 adds the card without exposure rules)
- Constraints: C1 ok; C2 ok (applies equally to Claude, Qwen and mock); C3 ok (filtering lives in mcp/orchestration; mg_core only gains
  a card field); C4 ok; C5 ok; C6 ok
- Risks: ImpossibleBench reports that hiding tests also lowered legitimate performance, so withholding may weaken useful critique;
  correlated metrics leak the audit signal (check against E44 clusters); a small audit set gives a noisy gap.
- From: C-05 (theme C)
- Score: 2.85 of 3.00 (evidence 3, novelty 3, user value 3, feasibility 2, testability 3). Evidence: four read works incl. a red-team result on single-evaluator optimisation. Novelty: no Round 6 feature partitions metrics into optimisable and audit sets; not found in read music works. User value: addresses the red-team metric-gaming finding directly. Feasibility: L in two parts. Testability: governance census plus fixture campaign, hash-checked audit set.

## OPP-06 Phrase and section structure by minimum description length, scored against the plan

- Theme: C
- Novelty: Round 6 segmented realised notes only inside one experiment (R6-053, E02's research script `segment_notes.py`, reporting
  segment count and order); no product analyzer returns a labelled hierarchical structure (phrases with repeat letters, sections, new vs
  repeated material over time) or scores plan-vs-detected agreement with standard segmentation measures. Dai et al. extract such
  structures for corpus analysis; turning them into a plan-adherence check for an LLM planning loop is new in the read literature.
- Sources:
  - arxiv:2010.07518 | Sec. 3.1 (structure string, Eq. 1 SDL), Sec. 3.3 (pair matching, cliques, search; 92% of human labels), Sec. 4.2 (sections from separators) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.07518.pdf | counted | "we model structural description as a form of data compression"
  - arxiv:2209.00182 | Sec. 3.3 (more than half of phrases repeat immediately; 79% of songs have 15-35% new material; Fig. 7 left) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted
  - url:colinraffel.com/publications/ismir2014mir_eval.pdf | Sec. 3.4 (boundary P/R/F within a window, pairwise label P/R/F, normalized conditional entropy) | C:/GIT/MidiGenesis/docs/lab/pdf/raffel2014.pdf | counted
- Code gap: `src/analysis/metric_form.cpp:116` (8bd65cb9) - form metrics reduce the bar self-similarity matrix to scalars (repeated-block coverage, boundary novelty) and return no phrase labels or sections; `src/analysis/structure_adherence.cpp:1` - sections are matched by order against the declared sections, never against a structure detected from the notes
- Change: add `analysis::detectStructure` in mg_core: from the existing transposition-normalized bar similarity (formSelfSimilarityMatrix)
  find matching phrase pairs of 2..16 bars, merge them into phrase sets, choose the labelling with the smallest structure description
  length (Dai et al. Eq. 1, h and g as documented defaults) by dynamic programming plus bounded search, and infer sections from
  non-repeating separators. Output: a structure string (for example `i4A8B8A8B8o2`), a per-decile new-vs-repeated material profile and,
  when the plan declares sections, agreement scores (boundary F at +-1 bar, pairwise label F, over/under-segmentation entropy, defined as
  in mir_eval Sec. 3.4 and reimplemented). Exposed read-only through `studio analyze --structure` and the existing score.sections MCP
  output (a `detected` block beside the declared one).
- Acceptance test: offline ctest with 50 seeded constructed songs per planted form (AABA with 8-bar phrases; verse-chorus ABAB C B; a
  through-composed song with no repeats): the detected string equals the planted labelling up to letter renaming in >= 45 of 50 for each
  repeating form; boundary F (+-1 bar) = 1.0 on exact planted repeats; the through-composed songs show no repeated letter in >= 45 of
  50; the pairwise label F implementation matches an independent stdlib reference on 20 random labelings within 1e-12; outputs
  byte-identical on rerun.
- Size: L (parts: (a) phrase-pair search, SDL selection and sections, <= 3 h; (b) agreement scores, decile profile, studio/MCP exposure
  and tests, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-053, R6-014, R6-016, R6-019 -> new (R6-053 counts segments in one experiment script; R6-014 measures seams at
  declared boundaries; neither labels repeated phrases nor scores plan-vs-detected agreement in the product)
- Constraints: C1 ok (search over repetitions, no learned model); C2 ok; C3 ok (mg_core, no Qt or network); C4 ok; C5 ok (no reference
  songs; published corpus figures are cited, not copied as targets); C6 ok
- Risks: SDL weights were hand-tuned on Chinese pop; songs without a clear melody line need the non-melodic labels; the agreement score
  can be gamed by planning trivial forms (pair with C-05); worst-case search time must be capped and reported.
- From: C-02 (theme C)
- Score: 2.65 of 3.00 (evidence 3, novelty 3, user value 2, feasibility 2, testability 3). Evidence: three counted works incl. Dai et al. with 92% agreement to human labels. Novelty: no product analyzer labels repeated phrases or scores plan-vs-detected structure. User value: checks that realised form matches the plan. Feasibility: L in two parts. Testability: 50 seeded songs per planted form with thresholds and an independent reference.

## OPP-07 Set-versus-set comparison that states its sample size and what it can detect

- Theme: C
- Novelty: the product compares two pieces (evaluate.compare) and measures within-batch duplicates and reference coverage
  (diversity.h), but has no set-level distribution comparison; Round 6 had none either (0 hits for kernel, overlap area, inter-set,
  two-sample). The kernel-metric paper shows that a distribution distance must report its sample budget and the changes it detects at
  that budget; a comparison command that computes its own detection profile on planted changes at the user's n was not found as a tool
  in the read literature.
- Sources:
  - doi:10.1007/s00521-018-3849-7 | Sec. 3.4.1-3.4.3 (intra-set and inter-set distances, Gaussian KDE with Scott's rule, KLD and overlapped area) | C:/GIT/MidiGenesis/docs/lab/pdf/yang-lerch2020.pdf | counted
  - arxiv:2610.34477 | Abstract; Sec. 1 (at 780 samples per side default kernels rarely detect rotations, always detect mean shifts) | C:/GIT/MidiGenesis/docs/lab/pdf/2610.34477.pdf | counted | "a reported kernel distance state its sample budget"
  - arxiv:2511.07268 | Sec. 3.1 and Table 1 (KLD and OA ranked model checkpoints as listener ratings did) | C:/GIT/MidiGenesis/docs/lab/pdf/2511.07268.pdf | red-team | "FMD, KLD, and OA closely align with human judgments in ranking model quality"
- Code gap: `include/midigenesis/analysis/diversity.h:99` (8bd65cb9) - analyzeBatchDiversity reports duplicates, nearest-neighbour distances and coverage for one batch; `absent: grep -rniE "inter.?set|two.?sample|permutation test" src/analysis include/midigenesis/analysis` (only a comment in diversity.cpp:3)
- Change: add `analysis::compareSets(A, B, features)` in mg_core and `studio compare-sets` (JSON): per registered symbolic metric, the
  Yang-Lerch intra/inter-set distance densities with overlap area and KLD; one permutation two-sample test (energy distance on
  standardized metric vectors, fixed seed, 9,999 permutations); and a sensitivity profile computed at the given n by planting three
  changes into resamples of A (0.5 SD mean shift on one metric, 50% contraction toward the mean as a diversity collapse, half the items
  duplicated) and reporting the detection rate over 100 seeded replicates. The output always names n per side and both set
  identities. Intended uses: engine-version regression on fixed briefs and seeds, album songs vs independent songs, and recorded
  provider arms.
- Acceptance test: offline ctest: (1) two independent seed batches of one engine over the same 24 briefs: permutation p >= 0.05 in >= 93
  of 100 seeded splits (type I near nominal); (2) the planted 50% contraction is detected in >= 80 of 100 replicates at n = 24; (3) OA of
  a set with itself is 1 within 1e-9; (4) the JSON schema test fails when n or the sensitivity profile is missing; (5) byte-identical
  rerun.
- Size: L (parts: (a) OA/KLD and the permutation test in mg_core with tests, <= 3 h; (b) sensitivity profile and studio command, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-005, R6-050, R6-102, R6-104 -> new (R6-005 reports metrics per song with seed variance; R6-050 estimates ICC;
  R6-102 and R6-104 compare pairs or album arms with their own measures; none tests two sets' distributions or reports detection power)
- Constraints: C1 ok (registry metrics, no neural embedding such as CLaMP); C2 ok; C3 ok; C4 ok; C5 ok (sets are the project's own
  outputs or declared fixtures); C6 ok
- Risks: the red-team result is about system ranking, not single pieces, so the command must never label a single song; small n gives low
  power, which the profile makes visible rather than fixes; metric redundancy (E44) inflates the vector dimension.
- From: C-03 (theme C); RP-176 notes C13-0, C16-1 merged
- Score: 2.65 of 3.00 (evidence 3, novelty 3, user value 2, feasibility 2, testability 3). Evidence: three read works incl. a red-team ranking result. Novelty: no set-level distribution comparison with its own detection profile in Round 6 or the read tools. User value: makes engine, album and provider comparisons state what n can detect. Feasibility: L in two parts. Testability: seeded splits with type-I and power thresholds.
- Lead notes: RP-176 C13-0 (state n and intervals; arxiv:2610.34477, already a source) and C16-1 (cross-part metrics next to a shuffled-pairing baseline; arxiv:2407.10462) are merged: the sensitivity profile adds a shuffled-pairing control for cross-part metrics.

## OPP-08 Note-level authorship ledger: who wrote each note, per track and section, and in the export

- Theme: D
- Novelty: MidiGenesis labels each proposal and revision with its author kind (person, Claude, Qwen, local model, algorithmic, mock, replay), but nothing answers which notes in the current song came from whom after promotions and person edits. The AI Song Contest documented authorship per song component (musician composed, AI generated then human curated, or both); Louie et al. measured ownership as a co-creation outcome; e-Science provenance requirements call for references to individual data elements so their origin can be queried. Round 6 built PROV lineage for paper tables (R6-081) and revision build provenance (R6-003), not note-level authorship.
- Sources:
  - arxiv:2010.05388 | Huang et al. 2020, Fig. 1 caption and Sec. 4 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.05388.pdf | counted | "musician composed, AI generated then human curated, or both"
  - doi:10.1145/3313831.3376739 | Louie et al. 2020, Results ownership ratings (PDF p.7) and Novice Up-Leveling, Agency, and Collaboration (PDF p.9) | C:/GIT/MidiGenesis/docs/lab/pdf/louie2020-chi-cococo-authorcopy.pdf | counted | "the less I personally compose, the less ownership I felt"
  - doi:10.1007/s10723-006-9055-3 | Miles et al. 2007, Sec. 4.2.2 Use Case 3 and Technical Requirements 2-3, p.10-11 | C:/GIT/MidiGenesis/docs/lab/pdf/miles2007.pdf | counted | "PASOA should provide for referencing of individual data elements"
- Code gap: `include/midigenesis/core/score.h:18` (9299b8e3) - notes carry a StableId but no origin; revisions carry author labels (history_search) yet `absent: rg -i "blame|noteAuthor|authorship share" src include` (9299b8e3) finds no per-note attribution, and `absent: rg -i "provenance|credit|author" src/export/package.cpp src/export/production_midi.cpp` shows exports carry no authorship.
- Change: (a) a Qt-free function walks the first-parent revision history and attributes every note of the head (by StableId) to the revision that created it and to any later revision that modified it, giving one of: person, model kind (Claude, Qwen, local model), algorithmic, model then person-edited, mock or replay (never upgraded to a model); (b) `studio provenance authorship --json` prints per-note, per-track and per-section shares; package export writes an opt-in `authorship.json` sidecar of labels and shares only; (c) a piano-roll overlay layer marks authorship with glyph or hatch (noncolor cue) and an accessible text summary.
- Acceptance test: a scripted history fixture (person writes melody; Claude bass candidate promoted; person edits 3 bass notes; algorithmic drums; one mock candidate promoted) gives the answer-key label for 100% of notes; shares per track sum to 1 within 1e-9; mock and replay notes are never labelled as a model; output is byte-identical on repeat; a planted secret and the prompt text in the history are absent from `authorship.json`.
- Size: L (parts: core attribution over the revision graph with fixture, M; CLI command and export sidecar, M; piano-roll overlay layer and accessible summary, M)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-081, R6-003, R6-093 -> new (R6-081 is table lineage for the paper, R6-003 is build provenance per revision, R6-093 logs loop decisions; none attributes notes to authors)
- Constraints: C1 ok (no model); C2 ok; C3 ok (attribution in Qt-free workspace code, overlay in src/pianoroll and src/gui); C4 ok (local data only); C5 ok (labels authorship, imitates nobody); C6 ok (scripted history fixture)
- Risks: notes re-created by a whole-score regeneration get new StableIds, so attribution follows identity, not musical similarity; documented as a limit, with a similarity-match option later. Authorship shares could be read as a legal statement; the UI words them as a record of edits.
- From: D-04 (theme D); RP-176 note C19-2 merged
- Score: 2.65 of 3.00 (evidence 3, novelty 3, user value 2, feasibility 2, testability 3). Evidence: three counted works incl. measured ownership ratings. Novelty: note-level authorship is in no Round 6 feature or read system. User value: a person and the paper can state who wrote which notes. Feasibility: L in three parts. Testability: scripted history fixture with an answer key.
- Lead notes: RP-176 C19-2 (datasheet-style origin record; doi:10.1145/3458723 Sec 3.3) is merged: the opt-in sidecar also carries the person's reference and licence declarations with declarer and date. C19-0 (per-revision provenance diff) is covered by R6-003 and R6-009.

## OPP-09 Brief minimisation before any provider send: flag non-musical personal details and offer a musical abstraction

- Theme: D
- Novelty: redaction today removes secrets, e-mails, paths and only the personal terms a person listed in advance. Song briefs are often dedications that name people, illnesses, places and dates, which the plan does not need. Ngong et al. detect and reformulate out-of-context information before it reaches a conversational agent; Mireshghallah et al. find song and poem generation among frequent disclosure contexts and call for context-specific nudges. The studio already has an offline brief parser that extracts the musical fields, so a music-specific contextual check is possible without any model. Round 6 redacted tool results (R6-047), not the content of the person's brief.
- Sources:
  - doi:10.18653/v1/2025.findings-acl.1343 | Ngong et al. 2025, Abstract, Sec. 1 and Sec. 2 contextual privacy definition | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2502.18509.pdf | counted | "identifying and reformulating out-of-context information in user prompts"
  - arxiv:2407.11438 | Mireshghallah et al. 2024 (Trust No Bot), Sec. 4.3 conversational contexts of sensitive topics | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.11438.pdf | counted | "These patterns can help designers develop context-specific nudges"
  - doi:10.1145/3613904.3642385 | Zhang et al. 2024, Sec. 1 Introduction (disclosure of other people's data) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2309.11653.pdf | counted
- Code gap: `src/ai/privacy.cpp:205` (9299b8e3) - personal data is replaced only for terms in the policy list; `include/midigenesis/ai/privacy.h:24` (9299b8e3) - personalTerms must be listed in advance, so an unlisted name or illness in a brief is sent as typed.
- Change: (a) an offline detector over the brief marks non-musical spans likely to be personal (person names outside the music vocabulary, kinship words with names, a health and life-event word list, dates, place names from a small gazetteer, phone-like numbers), using the existing parser to mark which spans carry musical fields; (b) before the first send of a brief, the consent and payload inspector shows the flagged spans with three explicit choices: send as written, send with flagged spans abstracted to categories (for example a family member, an illness), or send musical fields only; the choice is recorded with the request; nothing is changed silently and nothing is sent before the choice.
- Acceptance test: on a project-written fixture of 60 briefs with 120 planted personal spans and 40 clean musical briefs: span recall at least 0.9, at most 4 false flags in total on the clean briefs, the offline parser extracts identical musical fields from raw and abstracted briefs on 100/100, the recorded payload differs from the raw brief only inside flagged spans, and the test makes zero outbound connections.
- Size: L (parts: detector, word lists and fixture, M; inspector choices, recorded decision and abstracted send path, M)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-047, R6-116, R6-043 -> new (R6-047 redacts secrets in tool results, R6-116 probes prompt injection, R6-043 exports content-free audit; none inspects the person's brief for contextual disclosure)
- Constraints: C1 ok (word lists and rules; an optional local-Qwen rewrite arm stays optional and non-blocking); C2 ok (applies before Claude API or local Qwen sends); C3 ok (detector in src/ai outside mg_core, no network); C4 ok (strengthens consent before any connection); C5 ok; C6 ok (fixture-driven, no person needed)
- Risks: rule-based recall on names is limited and over-flagging song words (for example a song called Maria) annoys; the person always keeps send as written. Abstraction can remove emotional context a model would use; the musical-fields-only choice makes that trade explicit.
- From: D-05 (theme D); RP-176 note C10-1 merged as an optional arm
- Score: 2.65 of 3.00 (evidence 3, novelty 3, user value 2, feasibility 2, testability 3). Evidence: three counted works incl. a measured disclosure study. Novelty: no Round 6 feature inspects the brief for contextual disclosure; not a music tool feature in the read works. User value: privacy of every provider send. Feasibility: L in two parts. Testability: 60 planted briefs plus 40 clean with recall and false-flag thresholds.
- Lead notes: RP-176 C10-1 (route free-text requests to the local model first; arxiv:2604.12064) is merged only as the optional, non-blocking local-Qwen rewrite arm; making local routing mandatory fails C2.

## OPP-10 Tied-pattern constraints in the melody solver: repeats and transposed repeats as hard constraints

- Theme: A
- Novelty: Round 6 detected repetition and development after the fact (R6-016, R6-019, R6-099) and capped recurrence
  (R6-012); no feature lets a generator guarantee planned repetition inside a constraint-satisfying line. The
  MG-222 solver family has backward arc consistency, exact DP, uniform sampling and beam search, but only over
  neighbour (chain) constraints, so "bar 3 repeats bar 1 a fourth higher while every strong beat stays a chord tone
  and the phrase cadences" cannot be stated. MorpheuS fixes repeated-pattern pitches as hard constraints (only the
  first occurrence is a free variable); Pachet and Roy show that such non-local constraints break the Bellman
  property that chain DP relies on, so they need search with propagation. In the read literature this is done
  offline in research systems; it is not offered as an agent-facing tool.
- Sources:
  - doi:10.1109/taffc.2017.2737984 | p.1 abstract; p.7 section 5.4 "Hard constraints" (only the original occurrence's pitches are decided) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1812.04832.pdf | counted | "hard constraining long-term structure through the detected patterns"
  - doi:10.1007/s10601-010-9101-4 | p.5 section 1.3 "Controlling Markov chain generation" (non-local constraints violate the Markov/Bellman assumption; combinatorial search required) | C:/GIT/MidiGenesis/docs/lab/pdf/pachet2011-markov-constraints.pdf | open | "imposing that the first and last elements are equal obviously violates the Markovian hypothesis"
  - arxiv:2209.00182 | p.1 section 1 (long-term repetition does not emerge by itself; pasting phrases into a template cannot reproduce real songs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted | "long-term repetition structure, does not seem to emerge automatically"
  - doi:10.24963/ijcai.2025/1130 | p.1 section 1 (a CP model guarantees the rules in every solution) | C:/GIT/MidiGenesis/docs/lab/pdf/ijcai2025-1130-cp-chords.pdf | open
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
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-016, R6-019, R6-099, R6-012, R6-200 -> new (they detect or cap repetition, or place
  boundary tones; none adds generation-time repeat constraints to a solver)
- Constraints: C1 ok (exact search, no model); C2 ok (no provider; MCP tool field only); C3 ok (src/generators stays
  Qt- and network-free); C4 ok (offline); C5 ok (ties refer to the plan's own material, never a template piece);
  C6 ok (fully agent-completable)
- Risks: ties without development give literal repetition, which MorpheuS was criticised for (see A-03 risk); node
  budget may be hit on wide domains (report `search.budget_exhausted`, never a silent relaxation).
- From: A-01 (theme A)
- Score: 2.60 of 3.00 (evidence 3, novelty 2, user value 2, feasibility 3, testability 3). Evidence: four read works incl. MorpheuS with fixed-pattern constraints. Novelty: known in research systems, new to the plan. User value: planned repetition guaranteed instead of hoped for. Feasibility: M on the MG-222 solver seams. Testability: brute-force agreement on 300 problems, 100% thresholds.

## OPP-11 Telos-aware form cycles: prechorus build without tonic closure, tonic arrival on the chorus downbeat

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
  - arxiv:2010.07518 | p.6 section on harmony by position (Fig. 6; V-I transition 0.94 at section ends vs 0.47 elsewhere) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.07518.pdf | counted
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
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-013, R6-014, R6-200, R6-201, R6-217 -> new (they realise or check cadences at section ends and
  shape fills; none plans the cross-boundary tonic arrival at a section start)
- Constraints: C1 ok; C2 ok; C3 ok (src/generators and src/mgl Qt/network-free); C4 ok; C5 ok (a formal convention,
  no song material); C6 ok
- Risks: Nobile also describes anti-telos choruses and Temperley shows 41% of songs without sectional cadences, so a
  fixed rule would flatten styles; keep it per form and preset; R6-014/E17 held-out seam measures must not be called
  by the engine (same rule as R6-200).
- From: A-05 (theme A); RP-176 notes C02-1, C17-0 merged
- Score: 2.60 of 3.00 (evidence 3, novelty 2, user value 2, feasibility 3, testability 3). Evidence: three counted works with corpus counts. Novelty: form theory is known; a cross-boundary arrival rule is new to the plan. User value: prechorus-to-chorus arrival in every prechorus preset. Feasibility: M. Testability: 30 seeds per preset with 100% thresholds and unchanged hashes when off.
- Lead notes: RP-176 C17-0 (optional style-relative boundary cadence check) and C02-1 (phrase-end marking) point at works already cited here; their checker side is R6-217 and R6-014.

## OPP-12 Per-song expectancy profile from a short-term variable-order model

- Theme: C
- Novelty: Round 6 had no surprisal or predictability measure (0 hits for surprisal, information content, PPM, Markov in the 184
  features); nearest are R6-012 (exact-recurrence ceiling), R6-016 (development detector) and R6-223 (trivial-generator controls), which
  count repetition but not how predictable each note is in context. In the literature IDyOM-style information content is an analysis
  tool for listeners and corpora; using a song-only short-term model as a listening-free guard inside an AI composition loop (MCP and
  studio, next to the existing metric vector) was not found in the read works.
- Sources:
  - arxiv:2209.00182 | Sec. 3.1.3 (song-specific foreground model beats background), Sec. 3.3 and Fig. 7 right, Sec. 4.1.3 (Music Transformer below 1 bit for the last 30% of songs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf | counted
  - arxiv:2607.25787 | Sec. 2 (LTM vs STM, PPM over orders, IC and entropy, Eq. 1); Sec. 1 (querying predictions while a sequence is built) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2607.25787.pdf | open | "short-term model (STM), updated as the current sequence unfolds"
- Code gap: `src/analysis/analysis.cpp:354` (8bd65cb9) - melody.pitch_entropy is an order-0, position-free histogram entropy; `absent: grep -rniE "surpris|information content|ppm|variable.order|cross.entropy" src/analysis src/evolution include/midigenesis/analysis` (no hit)
- Change: add an expectancy family in mg_core (`src/analysis/metric_expectancy.cpp`): a count-based variable-order model (PPM with a
  fixed escape method, orders 0..5) over the melody line's pitch, interval and inter-onset viewpoints, fitted online on the analysed song
  only (no corpus, no stored model, no training step), returning per-note information content and entropy. Registry metrics (neutral
  descriptors, not preferences): `expectancy.ic_mean`, `expectancy.late_low_ic_share` (share of notes in the last 30% with IC < 1 bit,
  the Sec. 4.1.3 over-predictability signal) and `expectancy.boundary_ic_rise` (mean IC of the first notes after section starts minus
  mid-section mean); the per-note curve goes into the evaluation view and `studio analyze` JSON, and the metrics into `evaluate.metrics`.
- Acceptance test: offline ctest on constructed fixtures: (1) a 12-note hand-built melody matches per-note IC from an independent
  stdlib Python PPM in the test within 1e-9; (2) a constant repeated-pitch line gives `ic_mean` < 0.5 bit and uniformly random pitches
  over 48 semitones give `ic_mean` > 4 bits (R6-223's trivial generators can be reused once present); (3) a planted paste-loop transform
  (first 8 bars copied to fill the song) raises `late_low_ic_share` by >= 0.3 over the source song on each of 6 fixtures; (4) rerun is
  byte-identical; `governance.qt_free_core` still passes.
- Size: L (parts: (a) PPM model, per-note IC/entropy and the oracle test, <= 3 h; (b) registry metrics, metric cards, evaluation-view
  curve and studio/MCP exposure, <= 2 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-012, R6-016, R6-223, R6-149 -> new (none computes predictive information content; R6-223 supplies controls only)
- Constraints: C1 ok (count-based statistics of the analysed song itself, like the existing entropy metrics; no neural model, no corpus,
  no training); C2 ok (no provider); C3 ok (pure C++ in mg_core, no Qt or network); C4 ok (offline); C5 ok (no reference music); C6 ok
  (fixture tests only)
- Risks: the long-term (corpus) half of IDyOM is deliberately absent, so the measure is song-relative only; thresholds such as 1 bit come
  from one pop corpus (POP909) and must stay advisory; readers may treat low IC as "bad" although repetition is a style choice.
- From: C-01 (theme C); RP-176 note C17-1 merged
- Score: 2.55 of 3.00 (evidence 2, novelty 3, user value 3, feasibility 2, testability 3). Evidence: two read works, one with direct corpus results. Novelty: no surprisal measure in Round 6; song-only expectancy as a loop guard not found. User value: addresses the late-song over-predictability limitation without listening. Feasibility: L in two parts. Testability: oracle within 1e-9 and planted paste-loop fixtures.
- Lead notes: RP-176 C17-1 (bounded recurrence with a late-song predictability guard; arxiv:2209.00182 Sec 4.1.3, already a source) is the `expectancy.late_low_ic_share` metric here; the recurrence bound is R6-012.

## OPP-13 Over-constraint diagnosis: explain near-identical variants by the user constraint that binds

- Theme: D
- Novelty: the variant job today flags only byte-identical candidates (same as variant N) and a refused no-change outcome; it never tells the person why variants collapse. Louie et al. observed novices blaming themselves when the model was over-constrained and proposed detecting it and warning; the constraint-explanation literature gives a concrete, solver-agnostic method (deletion filters, minimal conflict and minimal correction sets, QuickXplain). Round 6 diversity work (R6-095, R6-102) selected or guarded distinct candidates inside the autonomous loop and the album; no feature attributes low variety to a person's own locks and settings.
- Sources:
  - doi:10.1145/3313831.3376739 | Louie et al. 2020 (Cococo), Discussion, novice self-blame and over-constraint warning, author copy PDF p.9-10 | C:/GIT/MidiGenesis/docs/lab/pdf/louie2020-chi-cococo-authorcopy.pdf | counted
  - doi:10.24963/ijcai.2021/601 | Gupta, Genc and O'Sullivan 2021, Sec. 1 Introduction and Sec. 2 Definitions 1-9 (relaxation, MUS, MCS), Sec. 3.1 QuickXplain | https://www.ijcai.org/proceedings/2021/0601.pdf (cached C:/GIT/MidiGenesis/docs/lab/pdf/ijcai2021-601.pdf) | open | "a minimal conflict does not necessarily give an intuitive explanation"
- Code gap: `src/orchestration/variant_jobs.cpp:582` (9299b8e3) - only an exact candidate-hash match sets sameAs; near duplicates pass silently; `src/gui/variant_generation_panel.cpp:30` (9299b8e3) - the only variety feedback is the text stored (same as variant N), with no cause.
- Change: after a variant job on the native offline route, compute pairwise musical distance of the stored variants with the existing detector library (src/analysis/diversity.cpp Jaccard); when the median similarity is above a stated threshold or a no-change refusal occurs, run a bounded deletion filter over the person-facing hard settings of the request (region locks inside the range, chosen-notes scope, fixed chord map, key and scale, track restriction, region length): re-run the deterministic generator with each setting relaxed (then pairs, cap 2k+1 runs), and report the minimal relaxations that restore variety, worded as the constraint, not the person (for example: variants match because 11 of 12 notes in bars 5-6 are locked; unlocking bar 6 gives distinct variants). Shown in the variant panel and as `studio variants explain --json`. Nothing is relaxed automatically.
- Acceptance test: 10 offline fixtures each with one planted binding constraint (all-but-one-note locked, one-bar region, fixed chord on every beat, single-pitch scale restriction, and so on) plus 10 unconstrained fixtures: the report names exactly the planted constraint on at least 9 of 10 and raises 0 warnings on the 10 unconstrained ones; reruns stay within the 2k+1 cap; the output is byte-identical on repeat; the song and the stored variants are unchanged (hashes).
- Size: M
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-095, R6-102, R6-010, R6-094 -> new (R6-095 keeps a distinct archive in the loop, R6-102 guards album duplicates, R6-010 reports objective conflicts between metrics, R6-094 locates musical faults; none attributes collapsed variety to the person's request settings)
- Constraints: C1 ok (no model; reruns of the native engine); C2 ok (provider route excluded from reruns, so no spend); C3 ok (analysis in mg_core/orchestration without Qt; panel in src/gui); C4 ok (offline only); C5 ok; C6 ok (planted fixtures, no person needed)
- Risks: rerun cost on long regions (bounded by the cap and region size); a relaxation that restores variety may not be musically the one the person would choose, so it is reported as an option list, never applied.
- From: D-02 (theme D)
- Score: 2.50 of 3.00 (evidence 2, novelty 3, user value 2, feasibility 3, testability 3). Evidence: two read works, Louie et al. with observed self-blame. Novelty: no feature attributes collapsed variety to the person's own settings. User value: people learn why variants look alike. Feasibility: M. Testability: 10 planted plus 10 clean fixtures, 9 of 10 and 0 false warnings.
- Lead notes: Shares the conflict-search core with OPP-01 (one implementation, two surfaces).

## OPP-14 Write key and tempo meta events only when the song declares them (no invented C major or 120 qpm)

- Theme: D
- Novelty: Round 6 reported what export drops (R6-027) and what an export and re-import changes (R6-028); no feature
  stops export from adding information the song never had. Every Composition has a key (default C major) and a tempo
  map that starts at 120 qpm, so a drum-only song or an imported SMF without key or tempo events is re-exported with a
  C major key signature and a 120 qpm tempo. Raffel and Ellis trace the surplus of C major key events in MIDI
  collections to software that inserts them automatically, and MusPy finds tempo peaks at editor default values; the
  product adds to that noise. Not found as a checked rule in the read toolkits.
- Sources:
  - url:colinraffel.com/publications/ismir2016extracting.pdf | Sec 2.4 (PDF p.3); Table 1 (PDF p.5: MIDI key events 0.400 overall, 0.167 when C major) | C:/GIT/MidiGenesis/docs/lab/pdf/raffel2016.pdf | counted | "automatically insert a C major key change at the beginning of the file"
  - arxiv:2008.01951 | Sec 4 Dataset analysis and Fig. 6 (PDF p.4: initial-tempo peaks at 100 and 120 qpm in LMD) | C:/GIT/MidiGenesis/docs/lab/pdf/ismir2020-muspy.pdf | counted | "often set as the default tempo values in music notation programs"
- Code gap: `src/midi/smf.cpp:312` (8bcfcbb1) - export writes a key signature at tick 0 for every song from the
  composition key, whose default is C major (`include/midigenesis/core/score.h:99`); `src/midi/smf.cpp:397` - import
  keeps that default when the file has no key event at tick 0; `src/core/time.cpp:28` - every TimeMap starts with a
  500000 us (120 qpm) tempo, which export writes at `src/midi/smf.cpp:305`.
- Change: add key-declared and tempo-declared provenance flags to Composition (schema bump with migration: existing
  projects and MGL songs read as declared, so their exports are unchanged; generated songs set them from the brief or
  preset). SMF import sets them only from real key (0x59) and tempo (0x51) events; export writes those events only
  when declared (readers then apply the SMF default) and names the omission in the export report once R6-027 lands;
  analysis that reads the declared key labels an undeclared key as undeclared instead of using C major (realised-key
  estimation is unaffected).
- Acceptance test: `core.r7_smf_declared_meta`: (1) an SMF fixture without key and tempo events, imported and
  re-exported, carries 0 key-signature and 0 tempo meta events and byte-identical note events; (2) a fixture with a
  declared D minor key and 96 qpm round-trips both events exactly; (3) every existing export golden is byte-identical;
  (4) a generated drum-only song without a key in its brief exports without a key event; (5) old project files open
  with both flags declared (migration test).
- Size: M (parts: flags, schema migration, import and export rule and tests, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-027, R6-028, R6-023, R6-137 -> new (R6-027 reports dropped events, R6-028 measures round-trip
  fidelity, R6-023 adds data-only renders, R6-137 property tests; none stops export from inventing key or tempo events)
- Constraints: C1 ok (no model); C2 ok (no provider); C3 ok (src/midi and src/core stay Qt- and network-free); C4 ok
  (offline); C5 ok (no music material); C6 ok (fixture SMF files written by the test)
- Risks: many DAWs display C major and 120 qpm when the events are absent, so the visible change is small; the schema
  bump touches the project format (migration test needed); code that silently relies on the declared key must be found
  and labelled.
- From: D-07 (lead-written; promoted from RP-176 note C08-1)
- Score: 2.50 of 3.00 (evidence 2, novelty 3, user value 2, feasibility 3, testability 3). Evidence: two counted works read by the lead, Raffel and Ellis with a direct key-accuracy table. Novelty: no Round 6 feature or read toolkit stops export from inventing key or tempo. User value: exports stop adding false key and tempo data (constitution principle IV). Feasibility: M on existing import and export code. Testability: SMF fixtures with exact event counts and unchanged goldens.

## OPP-15 Steering controls with a measured effect contract (and the inert wizard sliders)

- Theme: D
- Novelty: the composition wizard shows Complexity and Creativity sliders that the request builder never reads, and the brief parser sets a complexity value that nothing consumes. Louie et al. found people use sliders as proxy controls for density and register and are misled when the mapping is only correlational; FIGARO measures control fidelity per controlled feature. Round 6 checked CLI parameters for no-effect (R6-015) and ran parameter adherence as an experiment (R6-054); no feature gives every user-facing steering control a declared target observable, a dose-response test and a tooltip that states the measured effect.
- Sources:
  - doi:10.1145/3313831.3376739 | Louie et al. 2020, Results, Proxy Controls (PDF p.8) and Discussion, Bridging User Strategies (PDF p.10) | C:/GIT/MidiGenesis/docs/lab/pdf/louie2020-chi-cococo-authorcopy.pdf | counted
  - arxiv:2201.10936 | von Ruette et al. 2023 (FIGARO), Sec. 5.2 Description fidelity | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2201.10936.pdf | counted | "We also quantitatively evaluate the fidelity of generated sequences to the given condition."
  - arxiv:2010.05388 | Huang et al. 2020, Sec. 5.1 ML is not directly steerable | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.05388.pdf | counted
- Code gap: `src/gui/panels.cpp:175` (9299b8e3) - CompositionWizard::request() builds the constraint set from genre, tempo, key, duration and instruments only; the sliders created at `src/gui/panels.cpp:76` and `src/gui/panels.cpp:80` are never read; `src/ai/ai.cpp:599` (9299b8e3) - complexity is parsed from the prompt but has no consumer; creativity acts only as a step above 0.7 at `src/ai/ai.cpp:649`.
- Change: (a) a control-effect registry: every person-facing steering control (wizard sliders, energy targets, density, mood words) declares its target metric ids from the metric registry, the expected sign and the off-target fields that must not move; controls without a wired effect are either wired to the generator parameters they name or removed from the UI; (b) an offline dose-response sweep (5 settings x 8 seeds x 3 genre presets) writes a committed report; (c) each control's tooltip and the studio CLI show the measured effect from that report (for example: Complexity 0 to 100 raises note density by the reported amount; key and tempo unchanged), never an unmeasured claim.
- Acceptance test: for every registered control the median Spearman rho between setting and its target metric over the sweep is at least 0.8 and every off-target field (key, tempo, metre, section count) is identical across settings; a control registered with no effect fails the test (planted inert control caught); the GUI test finds no visible steering control missing from the registry; the sweep is byte-identical on repeat.
- Size: L (parts: control-effect registry (wiring the two wizard sliders is the handed chore), M; sweep harness and committed report, M; tooltip and CLI disclosure, S)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-015, R6-054, R6-199 -> new (R6-015 reports no-effect parameters of the legacy CLI only, files src/cli/param_parse.cpp; R6-054 runs an experiment; R6-199 shows metric validity cards, not control effects). The inert-slider finding alone could also be sent to engineering as a chore now.
- Constraints: C1 ok (no model; native generator parameters); C2 ok; C3 ok (sweep runs in mg_core and CLI; tooltip in src/gui); C4 ok (offline); C5 ok; C6 ok (all offline, thresholds fixed)
- Risks: some controls may have real but non-monotone effects; the contract then records the shape rather than forcing monotonicity. Removing a visible control changes the UI and may need a wording note in the IA catalogue.
- From: D-03 (theme D); slider wiring already a chore
- Score: 2.45 of 3.00 (evidence 3, novelty 2, user value 2, feasibility 2, testability 3). Evidence: three counted works incl. observed proxy-control use. Novelty: R6-015 and R6-054 check parameters; a per-control effect contract is new to the plan. User value: controls say what they measurably do. Feasibility: L in three parts. Testability: dose-response sweep with rho >= 0.8 and planted inert control.
- Lead notes: The inert wizard sliders are chore/wizard-steering-sliders; this direction keeps the registry, the sweep and the disclosure.

## OPP-16 Constraint-load cap for LLM requests: move engine-enforceable brief constraints out of the model's joint obligation

- Theme: B
- Novelty: two independent read works show that joint satisfaction of k constraints collapses multiplicatively
  (Vasileva 2026: 41% per constraint at k=8 gives 5.7% all-satisfied; pre-generation planning does not move the
  threshold) and that the same holds for musical constraints (Liu and Tang 2026: 0.630 at k=1, 0.044 at k=4). The
  product today asks the model for the whole MGL plan, including tempo, metre, key and section lengths, in one
  request and then announces divergences. Round 6 re-checked constraints after the fact (R6-017) and repaired them
  offline (R6-037, R6-091); no feature reduces what the model must satisfy jointly. The proposed lever is the only one
  both papers leave open without training: enforce some constraints outside the model.
- Sources:
  - arxiv:2608.12426 | p.1 abstract (k=8: 41% per constraint, 5.7% all); p.9 deployment implications (90% target: most models 1-2 constraints) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2608.12426.pdf | counted
  - doi:10.48550/arxiv.2609.23665 | p.1 abstract and Figure 1 (all-satisfied rate against k) | C:/GIT/MidiGenesis/docs/lab/pdf/2609.23665.pdf | counted | "satisfies 0.630 of single-constraint items but only 0.044 of four-constraint ones"
- Code gap: `src/orchestration/llm_song_plan.cpp:312` (9299b8e3) - one user turn carries the full brief and asks for
  the complete plan; every stated brief attribute is a model obligation.
- Code gap: `src/orchestration/llm_song_plan.cpp:483` (9299b8e3) - tempo and metre from the model are compared with the
  brief and announced as divergences instead of being fixed before the request.
- Change: an obligation counter classifies each brief attribute as engine-enforceable (tempo, metre, key and mode,
  section order and bar counts, target length, final cadence target) or model-required (melodic idea, harmony
  choice, arrangement character). Engine-enforceable attributes are written into a locked MGL header and section
  skeleton that the request presents as fixed (the model fills only the open slots), and the compiler keeps the
  locked fields when it loads the reply (a reply that changes them is a lint error, not a divergence). The request
  records `open_obligations` (count and list) in the plan record; a policy cap (default 3, configurable) splits a
  plan with more open obligations into sequential section-level requests.
- Acceptance test: offline on the 24 R6-004 briefs: (a) the obligation counter is deterministic and matches a
  hand-built answer key on all 24; (b) every request built carries `open_obligations` <= the cap; (c) with a scripted
  mock reply that ignores every header field, the realised song meets 100% of engine-enforceable brief attributes
  (today: divergence announced), checked by the R6-007 adherence fields; (d) a reply that edits a locked header field
  is rejected with a lint code. Optional non-blocking paid arm (needs an owner cap): all-satisfied rate of Claude and
  Qwen plans with and without the skeleton on the same briefs.
- Size: L (parts: P1 obligation counter, classification table and answer key, <= 2 h; P2 locked skeleton in the plan
  request and compiler lock check, <= 3 h; P3 section-level split above the cap, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-017, R6-053, R6-054, R6-091, R6-141, R6-142, R6-229 -> new (those measure or re-check adherence
  after generation; none changes what the model is asked to satisfy or caps it)
- Constraints: C1 ok (no training; deterministic enforcement); C2 ok (same official API and loopback Qwen paths); C3 ok (counter and skeleton in Qt-free orchestration and MGL); C4 ok (no new connection; offline route unchanged); C5 ok (no reference songs); C6 ok (mock and offline acceptance; paid arm optional)
- Risks: a locked skeleton can narrow musical options the model would have chosen well (record the off-target effect
  with R6-053 metrics); Vasileva 2026 measured text constraints, so the musical transfer rests mainly on Liu and Tang;
  section-level splitting adds requests and cost (count them in the plan record).
- From: B-02 (theme B); RP-176 notes C01-1, C03-1 merged
- Score: 2.35 of 3.00 (evidence 2, novelty 2, user value 3, feasibility 2, testability 3). Evidence: two counted works with direct collapse results. Novelty: the lever is known; capping model obligations is new to the plan. User value: addresses the constraint-collapse limitation of LLM plans directly. Feasibility: L in three parts. Testability: 24 briefs with an answer key and scripted mock replies.
- Lead notes: RP-176 C03-1 (adherence by number of simultaneous constraints) uses `open_obligations` as k; C01-1 (brief-to-plan fidelity with exposed sub-translations; doi:10.1007/978-3-031-37703-7_18) is the obligation list shown per request. C01-0 (per-field adherence) is R6-007.

## OPP-17 Split-leakage audit: held-out calibration pieces are transposed copies of calibration pieces

- Theme: C
- Novelty: a concrete finding in the current code plus a general check. In syntheticCalibrationSet the held-out split is `v % 4 == 3`;
  the electronic builder depends only on v mod 3, v mod 2 and the tonic, so held-out v = 3, 7, 11 share every rule input except the
  tonic with calibration v = 9, 1, 5; pop_rock held-out v = 11 shares progression, rhythm and tempo with v = 2 (tonic and one kick
  differ). The held-out coverage check therefore partly re-measures the calibration pieces. Round 6 froze folds and sealed a holdout
  (R6-020, R6-105, R6-245) but never checked splits for cross-split near-duplicates (0 hits for leak, calibration.cpp).
- Sources:
  - arxiv:1306.1461 | Sec. 2.3 (exact, recording, artist and version repetitions); Sec. 4.2 (artist filtering lowers reported accuracy) | C:/GIT/MidiGenesis/docs/lab/pdf/repro-sturm-gtzan-1306.1461.pdf | counted | "repetitions, mislabelings, and distortions"
  - doi:10.1007/978-3-030-58595-2_41 | Sec. 2.3 (training with test set feedback) | C:/GIT/MidiGenesis/docs/lab/pdf/2003.08505.pdf | counted | "Training with test set feedback leads to overfitting on the test set"
- Code gap: `src/analysis/calibration.cpp:210` (8bd65cb9) - split by `v % 4 == 3`; `src/analysis/calibration.cpp:128` and `:142` - electronic varies only by v % 3, v % 2 and tonic; `src/analysis/calibration.cpp:99` and `:103` - pop_rock progression, tempo and rhythm from v % 3 and (v / 3) % 3; `src/analysis/calibration.cpp:312` - held-out coverage computed on these pieces
- Change: (1) add a split-leakage check (mg_core function plus `studio splits check`): for any declared split (calibration bands, E04/E32
  folds, sealed holdout vs tuning prompts and fixture sets) report cross-split pairs by transposition-invariant similarity (diversity
  fingerprints, R6-219 representations once present) and by shared generator rule inputs; a freeze refuses a split with an undeclared
  pair above threshold. (2) The calibration regroup itself is the handed chore chore/calibration-split-v2; this direction re-runs
  the check after it lands and reports held-out coverage before and after.
- Acceptance test: offline ctest: (1) on the current set the check reports >= 3 electronic cross-split pairs with transposition-invariant
  similarity >= 0.95 (if it reports fewer, the finding is refuted and recorded as such); (2) after the chore's regroup, 0 cross-split pairs >= 0.8;
  (3) a planted transposed fixture copy across two folds fails the governance test; (4) held-out coverage is printed for both splits and
  the change is recorded; (5) deterministic.
- Size: L (parts: (a) check and tests, <= 2 h; (b) wiring into the fold and holdout freeze steps, <= 2 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-020, R6-105, R6-245, R6-049, R6-004 -> new (folds are frozen by seed and the holdout is authored blind, but no
  feature tests the splits for near-duplicate leakage; R6-049 changes bands' sources, not the split)
- Constraints: C1 ok; C2 ok; C3 ok (mg_core, no Qt or network); C4 ok; C5 ok (only the project's own synthetic pieces); C6 ok
- Risks: Builder::near octave folding may change a few intervals, so similarity may be just below 1.0 (threshold set at 0.95);
  regrouping shrinks the held-out set and may lower reported coverage, which must be reported, not tuned away.
- From: C-06 (theme C); calibration regroup already a chore
- Score: 2.35 of 3.00 (evidence 2, novelty 2, user value 3, feasibility 2, testability 3). Evidence: two counted works incl. Sturm's measured accuracy drop. Novelty: split checks are standard; a cross-split near-duplicate check is new to the plan. User value: the paper's held-out coverage claim rests on the split. Feasibility: L in two parts. Testability: current set, planted transposed copy and regroup thresholds.
- Lead notes: The regroup of the calibration split is chore/calibration-split-v2; this direction keeps the general check and its wiring into fold and holdout freezes.

## OPP-18 DAW round trip: re-import an externally edited MIDI file as a candidate against its origin revision

- Theme: D
- Novelty: Round 6 tested export fidelity (R6-027) and an export-reimport note comparison (R6-028) but never let a person bring DAW edits back into an existing song: today a MIDI import always creates a new workspace, and section markers that MidiGenesis itself writes are discarded on the way back. Composer's Assistant uses the DAW itself as the editing surface (empty items mark where to write; output written back into the project); IteraSong keeps one persistent project across rounds. No read system round-trips a DAW edit into a versioned, lock-checked song as a reviewable candidate with marker-borne region instructions.
- Sources:
  - doi:10.5281/zenodo.10265291 | Malandro 2023 (Composer's Assistant), Sec. 1 p.1 and App. C Using our model in REAPER | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2301.12525.pdf | counted | "the model output is written back into the user's project"
  - arxiv:2010.05388 | Huang et al. 2020 (AI Song Contest), Sec. 6.3 Support for parallel music and ML exploration | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.05388.pdf | counted
  - arxiv:2611.29225 | Lu et al. 2026 (IteraSong), System Design, State Control and App. A | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2611.29225.pdf | counted | "Each accepted edit becomes the starting state for the next interaction round."
- Code gap: `src/midi/smf.cpp:426` (9299b8e3) - import skips marker meta events (0x06) without reading them, although export writes every section label as a marker at `src/midi/smf.cpp:314`; `src/cli_ws/ws_cli.cpp:600` (9299b8e3) - import refuses any non-empty target (imports go only into a new workspace), so there is no path from a DAW edit back to the song it came from.
- Change: (a) SMF import reads 0x06 markers into sections (label, start bar; length to the next marker), reported as recovered sections; (b) new `midigenesis_ws import --into-existing DIR --base <revision> --as-candidate` and a studio action Import DAW edit as candidate: tracks matched by track name then channel, notes matched by (track, onset, pitch), the result stored as a candidate on a non-main branch with a note diff against the base; locked notes that changed are named and kept at their locked values; (c) marker texts starting with `mg:` (for example `mg: brighter chorus`) become region instructions spanning to the next marker, queued for the person, never run automatically.
- Acceptance test: offline fixture set of 20 exported songs, each rewritten by a scripted SMF editor with 6 planted DAW edits (velocity change, moved note, deleted bar, renamed track, tempo change, `mg:` marker): the candidate diff lists exactly the planted note edits (precision and recall 1.0), recovered sections equal the exported labels and bars on 20/20, every planted locked-note change is reported and not applied, `mg:` markers yield one pending region instruction each with the right bar range, and the main branch content hash is unchanged.
- Size: L (parts: marker read and section recovery in smf import, M; into-existing candidate import with diff and lock check, M; mg: marker instructions plus studio action, M)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-027, R6-028, R6-023, R6-224 -> new (they measure export drops and export-reimport fidelity into a fresh score; none imports into an existing workspace, recovers markers or creates a candidate)
- Constraints: C1 ok (no model; deterministic matching); C2 ok (no provider involved); C3 ok (SMF reading stays in Qt-free mg_core, GUI action in src/gui); C4 ok (no connection); C5 ok (person's own edits only); C6 ok (scripted SMF editor makes it agent-testable)
- Risks: DAWs rewrite channels, names and tick resolution differently, so name-then-channel matching may mis-pair tracks; mitigate with a mapping report and refusal on ambiguity. Quantised or humanised timing in the DAW can turn moves into delete plus add.
- From: D-01 (theme D); RP-176 note C08-2 merged
- Score: 2.35 of 3.00 (evidence 2, novelty 3, user value 2, feasibility 2, testability 3). Evidence: three counted works, IteraSong with measured error counts. Novelty: no read system round-trips a DAW edit into a versioned, lock-checked candidate. User value: people can finish songs in a DAW and come back. Feasibility: L in three parts. Testability: 20 exported songs with 6 planted edits each, precision and recall 1.0.
- Lead notes: RP-176 C08-2 (per-category canonical diff counts; doi:10.1145/3273024.3273027) is merged: the candidate diff reports synchronised-identical, synchronised-changed and non-synchronised notes, re-anchored per bar.

## OPP-19 Speech-free sonified lanes and MIDI-controller navigation for blind and low-vision producers

- Theme: D
- Novelty: the studio's accessibility work names widgets and notes for screen readers, but its curves (energy targets against measured energy, velocity and expression lanes) are visual, and received MIDI is shown as activity only. Metatla et al. built non-speech sonifications with reference tones for point estimation in DAW automation and found participants preferred them over speech while creating; Karpodini et al. found most blind and visually impaired producers use hardware controllers as accessibility tools. No read music-generation system offers sonified arc and lane review with controller navigation, and Round 6 had no accessibility feature.
- Sources:
  - doi:10.1007/s12193-016-0217-8 | Metatla et al. 2016, Sec. 3.4.1 Point estimation in automation graphs (PDF p.5) and Sec. 3.5.1 User feedback (PDF p.8, journal p.254) | https://link.springer.com/content/pdf/10.1007%2Fs12193-016-0217-8.pdf (cached C:/GIT/MidiGenesis/docs/lab/pdf/metatla2016.pdf) | open | "replacing the speech element with non-spoken output"
  - doi:10.1080/10447318.2025.2464899 | Karpodini et al. 2025, Abstract (PDF p.1) and Sec. 2 Related Work, screen-reader barriers in DAWs (PDF p.4) | https://www.open-access.bcu.ac.uk/16223/ (cached C:/GIT/MidiGenesis/docs/lab/pdf/bcu2025-haptic-daw.pdf) | open | "sixteen participants are using at least one hardware device"
- Code gap: `src/gui/energy_curve_panel.cpp:31` (9299b8e3) - the energy arc is described to assistive technology only as a static sentence about dashed and solid lines; `absent: rg -i "sonif|earcon|reference tone" src include` (9299b8e3) finds no sonification; `src/gui/midi_devices_dialog.h:5` (9299b8e3) - received MIDI is never used for navigation or editing.
- Change: (a) a Qt-free sonification builder turns a curve (intended and measured energy, velocity lane, expression lane, any per-bar metric) into a deterministic event list: value mapped to pitch on a fixed scale, low and high reference tones, a short earcon at bars where measured deviates from intended by more than a stated threshold; (b) Listen to curve and keyboard scrub actions in the energy curve panel and the lanes, played through the shared transport owner, never editing the song; (c) MIDI learn for a hardware encoder and two buttons: move the lane cursor by bar, change the value at the cursor (one undo step), play the point tone.
- Acceptance test: for fixture curves the event-list pitch is monotone in value (Spearman rho 1.0), reference tones sit at the fixed pitches, deviation earcons fall exactly on the planted deviation bars (precision and recall 1.0), output is byte-identical on repeat, playing changes no song hash; a keyboard-only test reaches and runs every new action through the accessibility tree; simulated CC input moves the cursor one bar per detent and a value change is one undo step.
- Size: L (parts: sonification builder and fixtures, M; panel and lane actions with keyboard scrub, M; MIDI learn mapping for encoder and buttons, M)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-199, R6-059, R6-197 -> new (R6-199 adds metric tooltips, R6-059 scripted journeys, R6-197 an operator walkthrough; no Round 6 feature covers accessibility or sonification)
- Constraints: C1 ok (no model); C2 ok; C3 ok (builder in mg_core with no Qt; playback and MIDI learn in src/gui and src/qt); C4 ok (local audio only); C5 ok; C6 ok (offline event-list and simulated-CC tests; usability with blind producers is future human evidence, not a gate)
- Risks: without a user study the mapping choices (pitch range, earcon) rest on the read literature only, and the claim must stay a capability claim. Sonification shares the audio output with the song and the screen reader, which the literature reports as a conflict; offer a duck or solo mode.
- From: D-06 (theme D)
- Score: 2.35 of 3.00 (evidence 2, novelty 3, user value 2, feasibility 2, testability 3). Evidence: two open works read in full, Metatla et al. with measured preference. Novelty: no Round 6 accessibility feature; not offered by read generation systems. User value: blind and low-vision producers can review curves. Feasibility: L in three parts. Testability: event-list fixtures, simulated CC, keyboard-only test.

## OPP-20 Pattern-preserving variable neighbourhood search toward a declared tension curve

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
  - doi:10.1016/j.eswa.2013.05.071 | p.9 section 4 (VNS vs GA, 100 paired runs, p = 0.016 and 5.4e-15) | C:/GIT/MidiGenesis/docs/lab/pdf/author_preprint_cp5.pdf | counted | "VNS is able to find a better solution than the GA"
  - bhandari2024-motifs-W4395093993 | p.4 section 2 "Symbolic Methods" (MorpheuS limits: patterns repeat without development, no structure evaluation) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2403.07995.pdf | red-team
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
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-013, R6-037, R6-092, R6-200 -> new (R6-013 realises at compile time; R6-037 re-realises a
  located span with a new seed; R6-092 stop rules; none adds a neighbourhood search over pitches with ties)
- Constraints: C1 ok (metaheuristic, no model); C2 ok; C3 ok (src/evolution and src/analysis stay Qt/network-free);
  C4 ok; C5 ok (project material only; MorpheuS's use of a template piece is not adopted); C6 ok
- Risks: optimising a tension proxy can overfit the proxy (keep the evaluation measure held out); pitch-only search
  repeats patterns without developing them (pair with A-06); tonal tension is one of several tension cues.
- From: A-03 (theme A); RP-176 note C17-2 merged
- Score: 2.30 of 3.00 (evidence 3, novelty 2, user value 2, feasibility 2, testability 2). Evidence: three read works incl. a paired VNS-vs-GA test. Novelty: VNS is known; tie-aware pitch VNS toward the declared curve is new to the plan. User value: tension curves realised more closely. Feasibility: L in two parts. Testability: paired sign test with p reported and a null allowed.
- Lead notes: RP-176 C17-2 (bar-level re-ranking toward a tension curve; arxiv:2511.19342) is merged as an optional objective; that work's trained model is not adopted (C1).

## OPP-21 Cache-stable request layout and explicit prompt-cache breakpoints for Claude role and plan requests

- Theme: B
- Novelty: the audit already stores cache creation and read tokens (R6-043 notes this), but the Claude request
  builder never marks a cache breakpoint, and no feature checks that the static part of a request (tool definitions,
  system prompt, kit text) stays byte-identical across turns and roles. Lumer et al. 2026 measured 41-80% lower cost
  on multi-turn agent sessions with caching and found that placing dynamic content last and excluding dynamic tool
  results gives more consistent gains than caching everything; Kapoor et al. 2024 argue that agent results are not
  interpretable without their cost. This is a cost and latency lever for the multi-turn role tool loop and repair
  turns, not covered by any R6 id.
- Sources:
  - arxiv:2601.06007 | p.1 abstract (41-80% cost, 13-31% TTFT); p.5 section 5.1 strategic cache boundary control | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2601.06007.pdf | counted | "naive full-context caching, which can paradoxically increase latency"
  - arxiv:2407.01502 | p.1-2 contributions 1 and 2 (cost-controlled evaluation; accuracy-cost Pareto) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.01502.pdf | counted
- Code gap: `src/qt/claude.cpp:71` (9299b8e3) - buildMessagesBody sends tools, system and messages without any
  cache_control breakpoint.
- Code gap: `src/orchestration/role_context.cpp:97` (9299b8e3) - the role context carries the base revision token and
  content revision; where such volatile fields land in the prompt decides whether the prefix can be reused.
- Change: (1) a request-layout rule for every provider request class: tools (sorted, frozen per role tool-set
  version) -> system (frozen kit text, no ids, dates or revision tokens) -> messages, with all volatile fields
  (revision tokens, brief, song summary, tool results) after the last breakpoint; (2) the Claude request builder sets
  cache breakpoints after the tool list and after the system prompt (at most 4 per request, per the official
  Messages API); (3) a governance check renders every request class from fixtures and fails when the static prefix
  differs between two turns or two sessions; (4) the cost view reports cache read share per request class. Local
  Qwen requests keep the same layout (LM Studio prefix reuse is a free side effect, not a claim).
- Acceptance test: offline: for each request class (plan, plan repair, role tool loop turns 1..n, critic,
  commentary), the bytes of tools+system are identical across all scripted turns and across two sessions with
  different songs (0 differing classes); a planted timestamp in a system prompt makes the governance check fail with
  the class named; the built Claude body carries breakpoints exactly where specified (golden JSON); a report lists,
  per class, the estimated static-prefix token count against the model's minimum cacheable length so classes below it
  are named, not assumed cached. Optional non-blocking paid arm (owner cap): cache_read_input_tokens > 0 from turn 2
  of a role tool loop and the cost difference against the same script without breakpoints.
- Size: M (parts: layout rule plus Claude breakpoints plus prefix-stability governance test, about 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-043, R6-044, R6-063, R6-113, R6-117 -> new (R6-043 records cache tokens; none places breakpoints
  or tests prefix stability)
- Constraints: C1 ok (no model work); C2 ok (official Messages API feature); C3 ok (change in src/qt provider layer and Qt-free prompt assembly, no network in core); C4 ok (no new connection; the provider-side cache lifetime must be named in the privacy summary, as src/ai/privacy.cpp:454 already does for schema caching); C5 ok; C6 ok (offline acceptance, paid arm optional)
- Risks: short system prompts may fall under the minimum cacheable length and gain nothing (the report names them);
  caches are model-scoped, so a pinned model change (R6-044) or a cascade (B-05) forfeits reuse; moving volatile
  fields can change prompt behaviour, so prompt version ids must change and stored digests stay comparable.
- From: B-03 (theme B)
- Score: 2.30 of 3.00 (evidence 2, novelty 2, user value 2, feasibility 3, testability 3). Evidence: two counted works, one with measured 41-80% cost reductions. Novelty: caching is known; prefix-stability checks are new to the plan. User value: lower cost and latency of multi-turn role loops. Feasibility: M. Testability: golden request bodies and planted volatile field.

## OPP-22 Anytime-valid paired A/B tests so optional model arms can stop early within budget

- Theme: C
- Novelty: every Round 6 entry used `Stopping rule: Fixed n` (experiments-r6.md) and the product's prompt A/B protocol stops only on
  budget or failures; looking at a fixed-n p-value after each paid pair inflates false positives, while an e-process stays valid at any
  stopping time. Round 6 had no sequential method (0 hits for sequential, e-value, optional stopping). E-processes are standard in
  statistics and web A/B platforms but were not found in the read music-generation or LLM-evaluation works.
- Sources:
  - arxiv:1512.04922 | Abstract; Sec. 1 and Fig. 1 (A/A test crosses the 95% line under continuous monitoring) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1512.04922.pdf | open | "wholly unreliable if users endogenously choose samples sizes by continuously monitoring"
  - arxiv:2210.01948 | Abstract; Sec. 2.5-2.6 (Ville's inequality, sequential tests from e-processes) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2210.01948.pdf | open | "remain valid at all stopping times"
- Code gap: `include/midigenesis/analysis/paired_stats.h:31` (8bd65cb9) - only fixed-n tests (Wilcoxon signed-rank, Holm, bootstrap); `specs/625-mg-625-prompt-kit-in-the-product/contracts/ab-protocol.md:65` - the A/B stop rule is a budget stop (80% of the cap), not an evidence stop
- Change: add a paired sign e-process (betting on per-brief win/loss with a fixed grid mixture of bets) and a confidence sequence for the
  win probability to the one statistics package (R6-002's package; a mirror in paired_stats only if a product caller needs it); let a
  protocol or runner entry declare `Stopping rule: e-process (reject at E >= 1/alpha; stop for futility at the budget cap)`, used only by
  optional paid or live-local arms; fixed-n confirmatory entries are unchanged.
- Acceptance test: offline seeded simulation in ctest: (1) under p(win) = 0.5 with a look after every pair up to n = 200, rejection rate
  <= 0.05 plus Monte Carlo error over 10,000 runs; (2) control: re-applying the fixed-n exact sign test after every pair rejects > 0.10
  (shows the inflation the method removes); (3) under p(win) = 0.75 the median stopping n is <= the fixed-n sign test's n for 80% power
  from the R6-121 calculator or closed form; (4) deterministic output.
- Size: M (parts: e-process, confidence sequence and simulation tests in one unit, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-121, R6-122, R6-126, R6-127, R6-092 -> new (power, TOST, deviation report and library validation are fixed-n;
  R6-092 stops the autonomous loop on quality and budget, not on statistical evidence)
- Constraints: C1 ok; C2 ok (model arms stay optional and go through the existing consent and budget path); C3 ok (statistics only); C4 ok
  (tests are offline simulations); C5 ok; C6 ok (no paid run needed to pass)
- Risks: e-processes have lower power than a fixed-n test at the planned n; Holm across families needs e-value-aware handling (keep
  sequential arms outside confirmatory families or use e-value multiplicity rules); bet grid must be frozen before data.
- From: C-04 (theme C)
- Score: 2.30 of 3.00 (evidence 2, novelty 2, user value 2, feasibility 3, testability 3). Evidence: two open works incl. measured A/A inflation. Novelty: standard statistics, new to the plan. User value: optional paid arms can stop early without inflating error. Feasibility: M. Testability: 10,000-run seeded simulation with error thresholds.

## OPP-23 Exactly-once mutating tools: idempotency keys and replayed replies for every state-changing MCP and studio tool

- Theme: B
- Novelty: Round 6 handled provider-side retries (R6-045 keeps automatic resend only for rate limits; R6-063 forbids
  resending uncertain provider requests) and stale-base refusal (R6-225), but nothing covers the reverse direction: an
  agent host (Claude Code over MCP, the studio CLI, the in-app tool loop) retrying a tool call whose reply was lost.
  Li 2026 shows that verification alone cannot be exactly-once under late commits and that offering keys cut
  duplicates from 28% to 4%; the second Li study shows idempotentHint-style annotations are descriptions, not a
  deduplication protocol. No R6 feature adds an operation identity to workspace mutations.
- Sources:
  - arxiv:2609.29095 | p.1 abstract; p.4 Proposition 2; p.19 harness instruction list | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2609.29095.pdf | counted | "agents reported success in 90% of the episodes in which they had duplicated"
  - arxiv:2611.23307 | p.1 section 1; p.2 section 2.1 (idempotentHint is a description, not a ledger) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2611.23307.pdf | counted | "Reusing an object identifier has not created an operation-deduplication protocol."
- Code gap: `src/mcp/song_workspace_tools.cpp:106` (9299b8e3) - song.propose takes no operation id; a retried call with
  the same base and score after a lost reply stores a second candidate on a new draft branch.
- Code gap: `src/workspace/workbench_bridge.cpp:69` (9299b8e3) - saveCandidate reuses only an empty leftover draft
  (MG-560); a committed duplicate is not detected.
- Code gap: `src/mcp/tool_registry.cpp:65` (9299b8e3) - idempotentHint is false for every mutating tool and nothing
  backs a retry; (orchestration candidate_store.cpp:87 dedups by result hash inside one task only).
- Change: add an optional `operation_key` (client-chosen, 16..64 chars) to every state-changing MCP tool, studio CLI
  command and in-app tool-loop call that writes to the Song Workspace Service. The service records key -> (argument
  digest, result) in the same transaction as the effect; a repeat with the same key and digest returns the stored
  result with `replayed: true` and changes nothing; the same key with a different digest is refused
  (`ws.op.key_conflict`). The in-app tool loop and the studio CLI attach keys automatically; MCP tool descriptions
  say to reuse the key on retry. Keys live in the workspace (no credentials, no transcripts).
- Acceptance test: an offline MCP stdio harness calls each mutating tool twice with the same key (simulating a lost
  reply) and once more after a planted late delivery of the first request: exactly one new revision/branch/candidate
  per key (event-count delta 1), byte-identical replies apart from `replayed`, 0 duplicates over all mutating tools;
  a key reused with different arguments exits with `ws.op.key_conflict`; the same calls without a key are reported
  as a duplicate census (expected > 0 today, documenting the gap); a kill between effect and reply followed by a keyed
  retry yields one effect (journal replay).
- Size: L (parts: P1 key table in the workspace schema plus service API and kill test, <= 3 h; P2 MCP tool schemas,
  CLI and tool-loop auto-keys, duplicate census harness, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-045, R6-063, R6-113, R6-115, R6-225, R6-026 -> new (R6 covers provider resend and stale bases;
  none gives a tool call an operation identity or tests a lost-reply retry of a workspace write)
- Constraints: C1 ok (no model); C2 ok (MCP stays the Claude Code path); C3 ok (service and schema change, no Qt or network in core); C4 ok (no connection added; fewer accidental writes); C5 ok (no musical content); C6 ok (fully offline harness)
- Risks: schema migration of the workspace store (needs a migration test); key retention growth (bound by age or
  count); agents that change the key on retry still duplicate (Li 2026 reports this as the residual case), so the
  census must keep counting unkeyed duplicates.
- From: B-01 (theme B)
- Score: 2.15 of 3.00 (evidence 2, novelty 2, user value 2, feasibility 2, testability 3). Evidence: two counted works, one with measured duplicate rates. Novelty: idempotency keys are known; none in Round 6. User value: no duplicate candidates after lost replies. Feasibility: L in two parts. Testability: stdio harness with planted late delivery and kill point.

## OPP-24 Verifier-gated local-first cascade: Qwen drafts, deterministic checks decide, Claude is offered only on failure

- Theme: B
- Novelty: routing today maps each role to one fixed target (offline or one provider profile), and the failover
  policy offers a provider switch only on rate limits, spend limits or overload. Chen et al. 2023 (FrugalGPT) show a
  cascade with an acceptance scorer can match the best single model at far lower cost; Ding et al. 2024 send up to 40%
  fewer calls to the large model without quality loss. Both learn their scorer or router; MidiGenesis already has
  deterministic acceptance checks (MGL lint, adherence, recurrence, seams), so the scorer needs no training. No R6 id
  routes by verifier outcome.
- Sources:
  - arxiv:2305.05176 | p.1 abstract (up to 98% cost reduction); section 3, Strategy 3 LLM cascade (generation scoring function plus sequential APIs) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2305.05176.pdf | counted
  - arxiv:2404.14618 | p.1 abstract (up to 40% fewer large-model calls); p.2 cost advantage definition and Llama-2 13b case | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2404.14618.pdf | counted | "make up to 40% fewer calls to the large model"
- Code gap: `src/orchestration/routing.cpp:26` (9299b8e3) - a route target is offline or one provider profile; there is
  no ordered list with an acceptance gate.
- Code gap: `src/ai/failover_policy.cpp:78` (9299b8e3) - SwitchProvider is offered only as a pause choice on
  rate/spend/overload, never on a failed check.
- Change: a per-role cascade policy (opt-in, stored in the workspace): ordered targets, for example offline engine ->
  loopback Qwen -> Claude, each step gated by the deterministic acceptance checks the role already has. When a step's
  output fails, the next step is never called automatically: the studio shows an escalation proposal with the failed
  checks, the estimated cost of the next step and the provider name, and the person accepts or declines (consent for
  that provider must already be recorded; autonomous mode queues the proposal and stops). Every escalation is logged
  with its reason; the cost view reports cost per accepted output per cascade (see B-06).
- Acceptance test: offline with two scripted mock providers (a "local" mock whose replies pass the checks on a frozen
  subset of the 24 R6-004 briefs and a "remote" mock that passes on more): the cascade reaches the remote-only
  acceptance count while the number of remote calls equals exactly the number of local failures; 0 remote calls
  without a recorded approval; 0 silent switches (each escalation has an announcement record); declined escalations
  leave the local result as a labelled candidate. Mechanism result only; mocks never count as model results. Optional
  non-blocking real arm (owner cap): acceptance rate and spend of loopback Qwen-first vs Claude-only on the same briefs.
- Size: L (parts: P1 cascade policy type, storage and router step, <= 3 h; P2 escalation proposal, approval record,
  autonomous-mode queueing and mock-pair test, <= 3 h)
- Placement: owner decision, first raised for Round 7 (a second paid step per role touches the no-silent-switch rule even when approved per
  escalation)
- Dedup: inspected R6-063, R6-091, R6-092, R6-095, R6-097 -> new (R6-063 forbids switching; R6-097 compares loop vs
  best-of-N on offline engines; none routes between providers by verifier outcome)
- Constraints: C1 ok (no learned router; deterministic checks); C2 ok (official API and loopback Qwen only); C3 ok (policy in Qt-free orchestration); C4 ok (no automatic remote call; every escalation person-approved and announced); C5 ok; C6 ok (scripted mocks; real arm optional)
- Risks: when the local model is much weaker the cascade adds latency and cost (Ding et al. report this regime as a
  router challenge); prompt caches are model-scoped, so cascades lose cache reuse (B-03); the official API guidance
  suggests measuring the strongest model at lower effort before building a cascade, which B-06 makes measurable.
- From: B-05 (theme B)
- Score: 2.15 of 3.00 (evidence 2, novelty 2, user value 2, feasibility 2, testability 3). Evidence: two counted works with measured cost results. Novelty: cascades are known; verifier-gated without a learned router is new to the plan. User value: lower spend when local output passes. Feasibility: L in two parts. Testability: two scripted mocks with exact call counts.

## OPP-25 Noise-aware compare: dominance only beyond the engine's own seed noise

- Theme: C
- Novelty: evaluate.compare decides `a_dominates` / `b_dominates` from one realisation of each version, so a reseed of the same plan can
  "win". Round 6 measured seed variance in an experiment (R6-050, E09) and added equivalence testing for registered experiments (R6-122)
  but left the product compare unchanged. Probability-of-outperforming with intervals and "inconclusive below measured noise" are
  recommended for ML benchmarks; applying them inside an AI composition tool's compare was not found in the read music works.
- Sources:
  - arxiv:2103.03098 | Sec. 4.1 (criteria to conclude: P(A > B) with percentile bootstrap, significant and meaningful); Sec. 4.2 (error rates of the criteria) | C:/GIT/MidiGenesis/docs/lab/pdf/2103.03098.pdf | counted | "statistically significant and meaningful"
  - arxiv:2606.20536 | Abstract (protocol); Sec. 4.1 (between-seed vs within-seed spread, CoV about 1.3%) | C:/GIT/MidiGenesis/docs/lab/pdf/2606.20536.pdf | counted | "treat any FID gap below the empirically measured"
- Code gap: `src/mcp/evaluation_tools.cpp:474` (8bd65cb9) - compare computes one metric vector per version and the relation from raw deltas, with no noise floor
- Change: add optional `reseed: k` to evaluate.compare and `studio compare` (default 0 keeps today's output, now labelled `single
  realisation`): realise each version's plan k times with distinct engine seeds (plan replay, R6-009), report per metric P(A > B) over the
  k x k pairs with a percentile bootstrap interval, label rows `indistinguishable` when the interval contains 0.5, and compute dominance
  only on objectives whose interval excludes 0.5.
- Acceptance test: offline ctest: (1) two versions realised from the same plan with different seeds, k = 8: >= 95% of rows
  `indistinguishable` and relation `none` or `equal`; (2) a planted plan change (doubled note density) makes the density metric
  distinguishable with the interval excluding 0.5; (3) k = 0 output equals today's except the added label (golden test); (4) byte-identical
  rerun.
- Size: L (parts: (a) P(A > B) and bootstrap interval in mg_core with tests, <= 2 h; (b) reseed path through plan replay and the MCP and
  studio outputs, <= 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-050, R6-122, R6-009, R6-010 -> new (E09 estimates variance offline, TOST is for experiments, plan replay and
  rankers do not label compare rows)
- Constraints: C1 ok; C2 ok; C3 ok (engine reseeds offline); C4 ok; C5 ok; C6 ok
- Risks: candidates without a stored plan cannot be reseeded (report `not_reseedable`); k realisations cost time on long songs (cap k and
  report it); dominance becomes rarer, which agents must handle.
- From: C-07 (theme C); RP-176 notes C03-2, C13-0 merged
- Score: 2.15 of 3.00 (evidence 2, novelty 2, user value 2, feasibility 2, testability 3). Evidence: two counted works with direct error-rate results. Novelty: known for ML benchmarks, new to the plan. User value: compare stops declaring winners inside seed noise. Feasibility: L in two parts. Testability: same-plan reseeds and planted density change.
- Lead notes: RP-176 C03-2 (seed spread with every engine comparison) and C13-0 (sample budget and seed intervals) point at works already cited here (arxiv:2606.20536, arxiv:2103.03098).

## OPP-26 Cost per accepted output: report spend per approved candidate, per role, provider and effort

- Theme: B
- Novelty: the cost view sums attempts, caps and provider shares, and R6-043 exports per-call cost; R6-092 records an
  anytime curve for the offline loop (mock and replay priced at 0). No view relates real spend to what the person
  kept. Kapoor et al. 2024 argue agent evaluations must be cost-controlled and read as accuracy-cost Pareto curves;
  the Holistic Agent Leaderboard reports such frontiers and found higher reasoning effort lowering accuracy in most
  runs, so effort settings need a per-outcome cost signal rather than a per-call one.
- Sources:
  - arxiv:2407.01502 | p.1 contribution 1 (cost-controlled evaluation); p.2 contribution 2 (joint accuracy-cost optimisation) | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.01502.pdf | counted | "AI agent evaluations must be cost-controlled"
  - arxiv:2510.11977 | p.1 abstract (higher reasoning effort reducing accuracy in most runs); p.3 Pareto frontiers of accuracy versus dollar and token cost | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.11977.pdf | counted
- Code gap: `include/midigenesis/workspace/cost_token_view.h:56` (9299b8e3) - the view has attempts, totals, caps and
  provider shares; no link from spend to approved candidates.
- Code gap: `src/ai/model_parameters.cpp:66` (9299b8e3) - effort levels are discovered per model, but nothing records
  which effort produced which accepted output.
- Change: attribute every settled attempt (including repairs, refusals and rejected candidates) to its task and role,
  join with the person's approvals, and report per role x provider x model x effort: spend, approved candidates,
  spend per approved candidate, and tasks with spend but no approval. Expose it in the cost view, `studio budget show
  --per-outcome --json` (R6-061 envelope) and the audit export. No new provider call.
- Acceptance test: offline on a hand-built workspace fixture with synthetic audit records priced by a test price table
  (known answer: 3 roles, 2 providers, 2 effort levels, one task with spend and no approval): every cell of the report
  matches the answer key exactly; unknown-cost attempts make the cell an upper bound, labelled as such; two runs give
  byte-identical JSON; mock and replay attempts stay at 0 USD and are labelled.
- Size: M (parts: attribution join and report type, CLI and view surface, fixture test; about 3 h)
- Placement: backlog proposal (first raised for Round 7)
- Dedup: inspected R6-043, R6-045, R6-063, R6-092, R6-096 -> new (per-call export and offline anytime curves exist;
  spend per approved output does not)
- Constraints: C1 ok; C2 ok; C3 ok (accounting in Qt-free workspace code); C4 ok (no connection); C5 ok; C6 ok (synthetic fixture)
- Risks: approval is a coarse outcome (a person may approve a weak candidate); small real samples make per-cell
  numbers noisy, so the report shows counts next to ratios and makes no ranking claim.
- From: B-06 (theme B); RP-176 note C11-1 merged
- Score: 2.10 of 3.00 (evidence 2, novelty 2, user value 1, feasibility 3, testability 3). Evidence: two counted works incl. HAL effort frontiers. Novelty: per-call cost exists; per-accepted-output cost is new to the plan. User value: operator-facing cost signal. Feasibility: M. Testability: synthetic audit fixture with an answer key.
- Lead notes: RP-176 C11-1 (record the effort parameter actually sent per call; arxiv:2510.11977, already a source) is merged: the effort column needs it; the served model id is R6-044.

## Strengthens Round 6

| R6 id | New evidence | Sources | From |
|---|---|---|---|
| R6-219 | Within-reference baseline of originality scores and an originality-over-time curve; a binary piano-roll similarity searched over shifts, transpositions and duration ratios for polyphonic copies (no training) | doi:10.1007/s42979-022-01220-y (Use cases 1-2, Eq. 1); arxiv:2509.13658 (Abstract; Sec. 1-2); both read by theme C | C-08 |
| R6-219 | Robustness fixtures per copy type (transposed, re-timed, segment-shuffled, melody-altered) with per-type flag rates | arxiv:2107.09889 (Sec 2; Table 3); pointer via RP-176, locator not re-verified by the lead | RP-176 C19-1 |
| R6-105 | Report the duplicate screen with a corpus self-similarity baseline and its miss rate at fixed precision | arxiv:2509.16662 (Sec 6.3, Tables 3-4); doi:10.1007/s42979-022-01220-y; pointer via RP-176 | RP-176 C18-2 |
| R6-028 | Separate round-trip counts for onsets and pitches versus durations, metre and tempo level | doi:10.48550/arxiv.2410.00210 (Table 5); Raffel and Ellis 2016 Sec 2.3; pointer via RP-176 | RP-176 C08-0 |
| R6-225 | Stale-but-disjoint false-refusal rate against a per-unit read-set check | doi:10.1016/j.softx.2026.103158 (R1 manuscript Sec 3.1); doi:10.1145/319566.319567 (Sec 3.1 p.218); pointer via RP-176 | RP-176 C07-0 |

## Dedup table

Theme-agent inspection plus the lead re-check (keyword search of name, scope, acceptance and files of all 184
features; see Method). Verdict `new` means no Round 6 feature requires the same observable change.

| Direction | From | R6 ids inspected | Verdict | Reason |
|---|---|---|---|---|
| OPP-01 | A-02 | R6-010, R6-017, R6-169, R6-170, R6-175; lead: R6-170, R6-175, R6-017 re-read | new | R6-010 is objective conflict in ranking, R6-017 brief-vs-plan conflicts, R6-170/175 MGL text diagnostics; none computes a minimal infeasible constraint subset |
| OPP-02 | A-04 | R6-053, R6-166, R6-170, R6-171, R6-013; lead: R6-053, R6-170 re-read | new | grammar export, fix-its and versioning of the existing language; none adds a harmony-relative theme notation |
| OPP-03 | A-06 | R6-016, R6-018, R6-099, R6-102, R6-103, R6-104; lead: R6-099, R6-102 re-read | new | detectors, planted transforms, maps and loops consume or measure development; none plans occurrence-level development with target similarity |
| OPP-04 | B-04 | R6-045, R6-092, R6-158, R6-159, R6-161, R6-164; lead: R6-092, R6-159, R6-209 re-read | new | different observable: structured claims measured at ingestion and a task status, not statement-level support of commentary text; strengthens the R6-159 guard but does not duplicate it |
| OPP-05 | C-05 | R6-051, R6-012, R6-113, R6-006, R6-010; lead: R6-006, R6-010 re-read | new | E10 measures exploitation once, R6-012 caps recurrence, R6-113 audits schemas and capability classes, R6-006 adds the card without exposure rules |
| OPP-06 | C-02 | R6-053, R6-014, R6-016, R6-019; lead: R6-014, R6-217 re-read | new | R6-053 counts segments in one experiment script; R6-014 measures seams at declared boundaries; neither labels repeated phrases nor scores plan-vs-detected agreement in the product |
| OPP-07 | C-03 | R6-005, R6-050, R6-102, R6-104; lead: R6-005, R6-056 re-read | new | R6-005 reports metrics per song with seed variance; R6-050 estimates ICC; R6-102 and R6-104 compare pairs or album arms with their own measures; none tests two sets' distributions or reports detection power |
| OPP-08 | D-04 | R6-081, R6-003, R6-093; lead: R6-003, R6-009 re-read | new | R6-081 is table lineage for the paper, R6-003 is build provenance per revision, R6-093 logs loop decisions; none attributes notes to authors |
| OPP-09 | D-05 | R6-047, R6-116, R6-043; lead: R6-047 re-read | new | R6-047 redacts secrets in tool results, R6-116 probes prompt injection, R6-043 exports content-free audit; none inspects the person's brief for contextual disclosure |
| OPP-10 | A-01 | R6-016, R6-019, R6-099, R6-012, R6-200; lead: R6-012, R6-016 re-read | new | they detect or cap repetition, or place boundary tones; none adds generation-time repeat constraints to a solver |
| OPP-11 | A-05 | R6-013, R6-014, R6-200, R6-201, R6-217; lead: R6-217, R6-014 re-read | new | they realise or check cadences at section ends and shape fills; none plans the cross-boundary tonic arrival at a section start |
| OPP-12 | C-01 | R6-012, R6-016, R6-223, R6-149; lead: R6-012 re-read | new | none computes predictive information content; R6-223 supplies controls only |
| OPP-13 | D-02 | R6-095, R6-102, R6-010, R6-094; lead: R6-095, R6-010 re-read | new | R6-095 keeps a distinct archive in the loop, R6-102 guards album duplicates, R6-010 reports objective conflicts between metrics, R6-094 locates musical faults; none attributes collapsed variety to the person's request settings |
| OPP-14 | D-07 | R6-027, R6-028, R6-023, R6-137; lead: R6-027, R6-028, R6-023, R6-137 read | new | R6-027 reports dropped events, R6-028 measures round-trip fidelity, R6-023 adds data-only renders, R6-137 property tests; none stops export from inventing key or tempo events |
| OPP-15 | D-03 | R6-015, R6-054, R6-199; lead: R6-015 re-read | new | R6-015 reports no-effect parameters of the legacy CLI only, files src/cli/param_parse.cpp; R6-054 runs an experiment; R6-199 shows metric validity cards, not control effects). The inert-slider finding alone could also be sent to engineering as a chore now. |
| OPP-16 | B-02 | R6-017, R6-053, R6-054, R6-091, R6-141, R6-142, R6-229; lead: R6-007, R6-017 re-read | new | those measure or re-check adherence after generation; none changes what the model is asked to satisfy or caps it |
| OPP-17 | C-06 | R6-020, R6-105, R6-245, R6-049, R6-004; lead: R6-049 re-read | new | folds are frozen by seed and the holdout is authored blind, but no feature tests the splits for near-duplicate leakage; R6-049 changes bands' sources, not the split |
| OPP-18 | D-01 | R6-027, R6-028, R6-023, R6-224; lead: R6-027, R6-028 re-read | new | they measure export drops and export-reimport fidelity into a fresh score; none imports into an existing workspace, recovers markers or creates a candidate |
| OPP-19 | D-06 | R6-199, R6-059, R6-197; lead: keyword accessib/sonif: 0 hits | new | R6-199 adds metric tooltips, R6-059 scripted journeys, R6-197 an operator walkthrough; no Round 6 feature covers accessibility or sonification |
| OPP-20 | A-03 | R6-013, R6-037, R6-092, R6-200; lead: R6-037 re-read | new | R6-013 realises at compile time; R6-037 re-realises a located span with a new seed; R6-092 stop rules; none adds a neighbourhood search over pitches with ties |
| OPP-21 | B-03 | R6-043, R6-044, R6-063, R6-113, R6-117; lead: R6-044 re-read | new | R6-043 records cache tokens; none places breakpoints or tests prefix stability |
| OPP-22 | C-04 | R6-121, R6-122, R6-126, R6-127, R6-092; lead: R6-002 re-read | new | power, TOST, deviation report and library validation are fixed-n; R6-092 stops the autonomous loop on quality and budget, not on statistical evidence |
| OPP-23 | B-01 | R6-045, R6-063, R6-113, R6-115, R6-225, R6-026; lead: keyword idempoten: R6-168, R6-251 only | new | R6 covers provider resend and stale bases; none gives a tool call an operation identity or tests a lost-reply retry of a workspace write |
| OPP-24 | B-05 | R6-063, R6-091, R6-092, R6-095, R6-097; lead: R6-063 re-read | new | R6-063 forbids switching; R6-097 compares loop vs best-of-N on offline engines; none routes between providers by verifier outcome |
| OPP-25 | C-07 | R6-050, R6-122, R6-009, R6-010; lead: R6-005, R6-050 re-read | new | E09 estimates variance offline, TOST is for experiments, plan replay and rankers do not label compare rows |
| OPP-26 | B-06 | R6-043, R6-045, R6-063, R6-092, R6-096; lead: R6-044, R6-045 re-read | new | per-call export and offline anytime curves exist; spend per approved output does not |

## Source table

Every work cited by a ranked direction. Read via = cached full text (hash-verified cache listed in
docs/lab/paper/archive/reread-audit/manifest.json, or the gitignored docs/lab/pdf/ open-access downloads).

| Work key | Locators | Directions | Read via |
|---|---|---|---|
| arxiv:1306.1461 | Sec. 2.3 (exact, recording, artist and version repetitions); Sec. 4.2 (artist filtering lowers reported accuracy) | OPP-17 | C:/GIT/MidiGenesis/docs/lab/pdf/repro-sturm-gtzan-1306.1461.pdf |
| arxiv:1511.01844 | Abstract; Sec. 3 (criteria largely independent) | OPP-05 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1511.01844.pdf |
| arxiv:1512.04922 | Abstract; Sec. 1 and Fig. 1 (A/A test crosses the 95% line under continuous monitoring) | OPP-22 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1512.04922.pdf |
| arxiv:2008.01951 | Sec 4 Dataset analysis and Fig. 6 (PDF p.4: initial-tempo peaks at 100 and 120 qpm in LMD) | OPP-14 | C:/GIT/MidiGenesis/docs/lab/pdf/ismir2020-muspy.pdf |
| arxiv:2010.05388 | Huang et al. 2020, Fig. 1 caption and Sec. 4; Huang et al. 2020, Sec. 5.1 ML is not directly steerable; Huang et al. 2020 (AI Song Contest), Sec. 6.3 Support for parallel music and ML exploration | OPP-08, OPP-15, OPP-18 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.05388.pdf |
| arxiv:2010.07518 | Sec. 3.1 (structure string, Eq. 1 SDL), Sec. 3.3 (pair matching, cliques, search; 92% of human labels), Sec. 4.2 (sections from separators); p.6 section on harmony by position (Fig. 6; V-I transition 0.94 at section ends vs 0.47 elsewhere) | OPP-06, OPP-11 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2010.07518.pdf |
| arxiv:2103.03098 | Sec. 4.1 (criteria to conclude: P(A > B) with percentile bootstrap, significant and meaningful); Sec. 4.2 (error rates of the criteria) | OPP-25 | C:/GIT/MidiGenesis/docs/lab/pdf/2103.03098.pdf |
| arxiv:2201.10936 | von Ruette et al. 2023 (FIGARO), Sec. 5.2 Description fidelity | OPP-15 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2201.10936.pdf |
| arxiv:2209.00182 | Sec. 3.3 (more than half of phrases repeat immediately; 79% of songs have 15-35% new material; Fig. 7 left); p.1 section 1 (long-term repetition does not emerge by itself; pasting phrases into a template cannot reproduce real songs); Sec. 3.1.3 (song-specific foreground model beats background), Sec. 3.3 and Fig. 7 right, Sec. 4.1.3 (Music Transformer below 1 bit for the last 30% of songs) | OPP-06, OPP-10, OPP-12 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2209.00182.pdf |
| arxiv:2210.01948 | Abstract; Sec. 2.5-2.6 (Ville's inequality, sequential tests from e-processes) | OPP-22 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2210.01948.pdf |
| arxiv:2305.05176 | p.1 abstract (up to 98% cost reduction); section 3, Strategy 3 LLM cascade (generation scoring function plus sequential APIs) | OPP-24 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2305.05176.pdf |
| arxiv:2402.08115 | p.9 section 5.2 "Critique consideration" and Table 1 (binary vs first-error vs all-errors feedback) | OPP-01 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2402.08115.pdf |
| arxiv:2404.14618 | p.1 abstract (up to 40% fewer large-model calls); p.2 cost advantage definition and Llama-2 13b case | OPP-24 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2404.14618.pdf |
| arxiv:2407.01502 | p.1-2 contributions 1 and 2 (cost-controlled evaluation; accuracy-cost Pareto); p.1 contribution 1 (cost-controlled evaluation); p.2 contribution 2 (joint accuracy-cost optimisation) | OPP-21, OPP-26 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.01502.pdf |
| arxiv:2407.11438 | Mireshghallah et al. 2024 (Trust No Bot), Sec. 4.3 conversational contexts of sensitive topics | OPP-09 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2407.11438.pdf |
| arxiv:2503.13657 | p.2 Figure 1 taxonomy (3.1 premature termination, 3.2 no or incomplete verification) | OPP-04 | C:/GIT/MidiGenesis/docs/lab/pdf/2503.13657.pdf |
| arxiv:2510.11977 | p.1 abstract (higher reasoning effort reducing accuracy in most runs); p.3 Pareto frontiers of accuracy versus dollar and token cost | OPP-26 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.11977.pdf |
| arxiv:2510.20270 | Sec. 5 and Fig. 7 (hidden tests vs full access vs read-only) | OPP-05 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2510.20270.pdf |
| arxiv:2511.07268 | Sec. 3.1 and Table 1 (KLD and OA ranked model checkpoints as listener ratings did) | OPP-07 | C:/GIT/MidiGenesis/docs/lab/pdf/2511.07268.pdf |
| arxiv:2601.06007 | p.1 abstract (41-80% cost, 13-31% TTFT); p.5 section 5.1 strategic cache boundary control | OPP-21 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2601.06007.pdf |
| arxiv:2606.09863 | p.1 abstract and section 1 (judges <= 0.65 AUROC; anchoring on confident closing language) | OPP-04 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2606.09863.pdf |
| arxiv:2606.20536 | Abstract (protocol); Sec. 4.1 (between-seed vs within-seed spread, CoV about 1.3%) | OPP-25 | C:/GIT/MidiGenesis/docs/lab/pdf/2606.20536.pdf |
| arxiv:2607.25787 | Sec. 2 (LTM vs STM, PPM over orders, IC and entropy, Eq. 1); Sec. 1 (querying predictions while a sequence is built) | OPP-12 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2607.25787.pdf |
| arxiv:2608.12426 | p.1 abstract; p.2 findings 1-3 (all-k success 5.7% at k=8; planning does not move the threshold); p.1 abstract (k=8: 41% per constraint, 5.7% all); p.9 deployment implications (90% target: most models 1-2 constraints) | OPP-02, OPP-16 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2608.12426.pdf |
| arxiv:2609.29095 | p.1 abstract; p.4 Proposition 2; p.19 harness instruction list | OPP-23 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2609.29095.pdf |
| arxiv:2610.03589 | Abstract; Sec. 5.1 (single-evaluator preference optimisation on MusicGen-small) | OPP-05 | C:/GIT/MidiGenesis/docs/lab/pdf/2610.03589.pdf |
| arxiv:2610.34477 | Abstract; Sec. 1 (at 780 samples per side default kernels rarely detect rotations, always detect mean shifts) | OPP-07 | C:/GIT/MidiGenesis/docs/lab/pdf/2610.34477.pdf |
| arxiv:2611.10063 | p.1 abstract (98% claimed completion, 14.1% silently wrong; measure-then-claim 3.2%, claim precision 64% to 96%; ablation attributes it to the claim contract) | OPP-04 | C:/GIT/MidiGenesis/docs/lab/pdf/2611.10063.pdf |
| arxiv:2611.23307 | p.1 section 1; p.2 section 2.1 (idempotentHint is a description, not a ledger) | OPP-23 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2611.23307.pdf |
| arxiv:2611.29225 | Lu et al. 2026 (IteraSong), System Design, State Control and App. A | OPP-18 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2611.29225.pdf |
| bhandari2024-motifs-W4395093993 | p.13 section 5 "Mastering Advanced Compositional Techniques" (similarity-conscious generator that can go back and refine); p.4 section 2 "Symbolic Methods" (MorpheuS limits: patterns repeat without development, no structure evaluation) | OPP-03, OPP-20 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2403.07995.pdf |
| doi:10.1007/978-3-030-58595-2_41 | Sec. 2.3 (training with test set feedback) | OPP-17 | C:/GIT/MidiGenesis/docs/lab/pdf/2003.08505.pdf |
| doi:10.1007/s00521-018-3849-7 | Sec. 2.2.2, p. 4 (danger of custom metrics); Sec. 3.4.1-3.4.3 (intra-set and inter-set distances, Gaussian KDE with Scott's rule, KLD and overlapped area) | OPP-05, OPP-07 | C:/GIT/MidiGenesis/docs/lab/pdf/yang-lerch2020.pdf |
| doi:10.1007/s10462-022-10149-w | p.1 abstract; section 4 "Brief review and simple explanation of QX" (PDF p.8) | OPP-01 | C:/GIT/MidiGenesis/docs/lab/pdf/rodler2022-quickxplain.pdf |
| doi:10.1007/s10601-010-9101-4 | p.5 section 1.3 "Controlling Markov chain generation" (non-local constraints violate the Markov/Bellman assumption; combinatorial search required) | OPP-10 | C:/GIT/MidiGenesis/docs/lab/pdf/pachet2011-markov-constraints.pdf |
| doi:10.1007/s10723-006-9055-3 | Miles et al. 2007, Sec. 4.2.2 Use Case 3 and Technical Requirements 2-3, p.10-11 | OPP-08 | C:/GIT/MidiGenesis/docs/lab/pdf/miles2007.pdf |
| doi:10.1007/s12193-016-0217-8 | Metatla et al. 2016, Sec. 3.4.1 Point estimation in automation graphs (PDF p.5) and Sec. 3.5.1 User feedback (PDF p.8, journal p.254) | OPP-19 | https://link.springer.com/content/pdf/10.1007%2Fs12193-016-0217-8.pdf (cached C:/GIT/MidiGenesis/docs/lab/pdf/metatla2016.pdf) |
| doi:10.1016/j.eswa.2013.05.071 | p.9 section 4 (VNS vs GA, 100 paired runs, p = 0.016 and 5.4e-15) | OPP-20 | C:/GIT/MidiGenesis/docs/lab/pdf/author_preprint_cp5.pdf |
| doi:10.1023/a:1009897225381 | p.8 section 2.3 "Problem Structuring" (harmonisation plan, then a simple constraint realisation) | OPP-02 | C:/GIT/MidiGenesis/docs/lab/pdf/doi_10.1023_A_1009897225381.pdf |
| doi:10.1080/10447318.2025.2464899 | Karpodini et al. 2025, Abstract (PDF p.1) and Sec. 2 Related Work, screen-reader barriers in DAWs (PDF p.4) | OPP-19 | https://www.open-access.bcu.ac.uk/16223/ (cached C:/GIT/MidiGenesis/docs/lab/pdf/bcu2025-haptic-daw.pdf) |
| doi:10.1109/taffc.2017.2737984 | p.1 abstract; p.7 section 5.4 "Hard constraints" (only the original occurrence's pitches are decided); p.7 sections 5.4 and 6.1 (move types, first descent, backtrack 4 slices); p.9 Fig. 8-9 (objective over moves) | OPP-10, OPP-20 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-1812.04832.pdf |
| doi:10.1109/tmm.2022.3161851 | p.8 section VII, discussion of Table III (theme gap; the model mistimes theme reuse) | OPP-03 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2111.04093.pdf |
| doi:10.1145/3313831.3376739 | Louie et al. 2020, Results ownership ratings (PDF p.7) and Novice Up-Leveling, Agency, and Collaboration (PDF p.9); Louie et al. 2020 (Cococo), Discussion, novice self-blame and over-constraint warning, author copy PDF p.9-10; Louie et al. 2020, Results, Proxy Controls (PDF p.8) and Discussion, Bridging User Strategies (PDF p.10) | OPP-08, OPP-13, OPP-15 | C:/GIT/MidiGenesis/docs/lab/pdf/louie2020-chi-cococo-authorcopy.pdf |
| doi:10.1145/3613904.3642385 | Zhang et al. 2024, Sec. 1 Introduction (disclosure of other people's data) | OPP-09 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2309.11653.pdf |
| doi:10.14746/ism.2021.21.4 | p.5 (journal p.61) on thematic concept albums (recurring musical elements across songs) | OPP-03 | C:/GIT/MidiGenesis/docs/lab/pdf/ism2021-concept-albums.pdf |
| doi:10.18653/v1/2025.findings-acl.1343 | Ngong et al. 2025, Abstract, Sec. 1 and Sec. 2 contextual privacy definition | OPP-09 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2502.18509.pdf |
| doi:10.24963/ijcai.2021/601 | Gupta, Genc and O'Sullivan 2021, Sec. 1 Introduction and Sec. 2 Definitions 1-9 (relaxation, MUS, MCS), Sec. 3.1 QuickXplain | OPP-13 | https://www.ijcai.org/proceedings/2021/0601.pdf (cached C:/GIT/MidiGenesis/docs/lab/pdf/ijcai2021-601.pdf) |
| doi:10.24963/ijcai.2025/1130 | p.1 section 1 (a CP model guarantees the rules in every solution) | OPP-10 | C:/GIT/MidiGenesis/docs/lab/pdf/ijcai2025-1130-cp-chords.pdf |
| doi:10.30535/mto.17.1.8 | pp.4-5 paragraph [2.9] and Table 4 (118 of 200 songs have sectional cadences; V-I 32%, IV-I 18.5%) | OPP-11 | C:/GIT/MidiGenesis/docs/lab/pdf/mto-temperley2011-cadential-iv.pdf |
| doi:10.30535/mto.28.3.8 | p.2 paragraphs [0.1] and [1.1] (tonic in verse, pre-dominant to dominant in prechorus, cadence at chorus onset) | OPP-11 | C:/GIT/MidiGenesis/docs/lab/pdf/mto-nobile2022-teleology.pdf |
| doi:10.31224/7995 | p.1 abstract; Table 4 (PDF p.9) and repair-effect results (PDF p.11); p.1 abstract (symbolic-first variant used 78.7% fewer model calls; a contract placed before generation lowered first-attempt satisfaction) | OPP-01, OPP-02 | C:/GIT/MidiGenesis/docs/lab/pdf/ding2026-engrxiv-struspec.pdf |
| doi:10.48550/arxiv.2609.23665 | p.1 abstract and Figure 1 (all-satisfied rate against k) | OPP-16 | C:/GIT/MidiGenesis/docs/lab/pdf/2609.23665.pdf |
| doi:10.5281/zenodo.10265291 | Malandro 2023 (Composer's Assistant), Sec. 1 p.1 and App. C Using our model in REAPER | OPP-18 | C:/GIT/MidiGenesis/docs/lab/pdf/arxiv-2301.12525.pdf |
| doi:10.5281/zenodo.849479 | p.4 sections X-XI (terminal set C, L, A, H, S, X, R; per-chord realisation; approach tone forces a following chord tone) | OPP-02 | C:/GIT/MidiGenesis/docs/lab/pdf/doi_10.5281_zenodo.849479.pdf |
| url:colinraffel.com/publications/ismir2014mir_eval.pdf | Sec. 3.4 (boundary P/R/F within a window, pairwise label P/R/F, normalized conditional entropy) | OPP-06 | C:/GIT/MidiGenesis/docs/lab/pdf/raffel2014.pdf |
| url:colinraffel.com/publications/ismir2016extracting.pdf | Sec 2.4 (PDF p.3); Table 1 (PDF p.5: MIDI key events 0.400 overall, 0.167 when C major) | OPP-14 | C:/GIT/MidiGenesis/docs/lab/pdf/raffel2016.pdf |
| zhou2024-can-W4401306660 | p.2 section 1, Figure 1 discussion (models copy the motif or miss form AB) | OPP-03 | C:/GIT/MidiGenesis/docs/lab/pdf/2407.21531.pdf |

## Rejected candidates

### Theme-agent rejections (carried over unchanged)

| Theme | Title | Source | Failed check | Note |
|---|---|---|---|---|
| A | Constrained (feasible-infeasible) MAP-Elites "variation map" for section alternatives | arxiv:1504.04909; doi:10.1109/tg.2020.3046133 (arXiv 2003.03377, read) | duplicate | Novelty archive, QD grid and deterministic crowding already exist (`src/evolution/diversity_search.cpp`, MG-279); R6-011 exposes QD search and R6-095 keeps a diversity archive; a second population for infeasible elites alone is an extension, not a direction |
| A | Multi-objective (Pareto) melody harmonisation search | doi:10.5281/zenodo.849964; doi:10.1007/s11047-018-9685-y | duplicate | Pareto acceptance exists in MG-280 local refinement; R6-010 adds conflict diagnostic and Chebyshev ranking |
| A | Tension-conditioned dual-level beam search | arxiv:2511.19342 | C1 | requires a trained transformer; the search idea without a model is taken up in A-03 |
| A | Theme-conditioned or cascaded whole-song generation | doi:10.1109/tmm.2022.3161851; arxiv:2405.09901 | C1 | trained models; plan-then-generate already is the MGL compile path; the symbolic part (planned theme reuse) is A-06 |
| A | Max-order Markov constraint against copying during generation | doi:10.1609/aaai.v28i1.9126 | FR-004 (not read) | publisher bot check, not bypassed; post-hoc screens R6-008 and R6-102 cover the observable today |
| A | Phrase-level repetition labels (AABA per section) as a plan field | arxiv:2209.00182; arxiv:2010.07518 | duplicate | MGL PHRASE blocks with motif references and TRANSFORM already express labels; R6-016 and R6-099 detect occurrences |
| A | Film "clause" theme type for phrase_architecture | doi:10.30535/mto.22.1.3 | novelty (polish) | one more catalogue structure beside the eight in `src/generators/phrase_architecture.cpp`; not a new direction |
| A | Album-wide tonal plan solved as a CP model (Harmoniser layer 1) | doi:10.24963/ijcai.2025/1130 | duplicate | R6-100 album relation plan and R6-101 sequencing with an exact baseline cover key and tempo relations between tracks |
| A | Unary-constraint neural sampling (Anticipation-RNN, rule-guided diffusion) | red-team C03-R1 entries doi:10.1007/s00521-018-3868-4, arxiv:2402.14285 (not opened by this agent) | C1 | trained models; exact unary constraints are already met by the MG-222 solvers |
| B | Self-critique revision loop without an external verifier | arxiv:2310.01798 p.8 section 6 (models struggle to self-correct without external feedback) | duplicate | R6-037 already removed self-critique; Huang et al. support keeping it removed |
| B | LLM repair vs resample for failed plans | arxiv:2608.25920 p.1 | duplicate | R6-037 and R6-097 compare located repair and resample at matched budget |
| B | Artifact-exclusive role communication (AECP) | arxiv:2610.06481 p.1 abstract | duplicate | role context is already artifact-only (src/orchestration/role_context.cpp:90-135); commitment screening overlaps R6-017 re-check |
| B | Learned small/large router for role requests | arxiv:2404.14618 p.2 (trains a router) | C1 | training a router is out of active scope; replaced by the verifier-gated cascade B-05 |
| B | Automatic provider drift canary on a paid probe set | arxiv:2307.09009 p.1 (behaviour of the same service changes substantially) | C4 | would contact providers without a person's request; pinned-model records are R6-044 |
| B | Tool-call budget and denial-of-wallet guards | arxiv:2609.28585 p.1 | duplicate | R6-117 probes loop limits, call fan-out and spend past reservation |
| B | LLM judge as completion monitor | arxiv:2606.09863 p.1 abstract (judges <= 0.65 AUROC) | C6 | needs paid judge calls to run and the source shows it fails; B-04 uses deterministic measurement instead |
| C | Frechet Music Distance or kernel distances on CLaMP embeddings as a set metric | arxiv:2412.07948 (read); arxiv:2610.34477 | C1 | needs a pretrained neural music embedding model; C-03 keeps the idea with registry features only |
| C | Learned per-sample music quality score as a guard | arxiv:2603.22677 (red-team register entry, PDF not opened) | C1 | learned neural quality model; also not read, so not a source |
| C | Originality as a function of training epoch | doi:10.1007/s42979-022-01220-y | C1 | requires training a model; the baseline/time-profile parts moved to C-08 |
| C | Metamorphic testing of generators, analyzers and metrics | arxiv:2209.00182 (motivation only) | duplicate | R6-136..R6-140 and R6-143 already plan relations, harness and census |
| C | Brief-paraphrase robustness of the parser | none beyond Round 6 | duplicate | R6-141, R6-142, R6-144 |
| C | Power and MDE calculator, TOST, multiverse | arxiv:2103.03098 | duplicate | R6-121, R6-122, R6-125 |
| C | Published POP909 structure statistics (50-90% repeated coverage, 15-35% new material) as hard style bands | arxiv:2010.07518, arxiv:2209.00182 | duplicate | R6-049 freezes the band source list; adding sources would change a frozen feature; C-02 reports the figures as advisory only |
| C | LLM-based monitor for metric gaming transcripts | arxiv:2510.20270 Sec. 6 | C6 | the monitor needs a paid model arm to function as the primary check; C-05 keeps an offline guard instead |
| C | Known-groups construct validity of metrics | doi:10.1007/s00521-018-3849-7 | duplicate | R6-145, R6-146, R6-148 |
| D | Editable intermediate steps of the AI song chain (run step by step, edit intermediate data) | doi:10.1145/3491102.3517582 (Wu et al. 2022, AI Chains, Sec. 1) | duplicate | MG-452 plan editor and MG-592 AI song flow already expose the brief, plan and task list as editable intermediate steps before generation |
| D | Echo the resolved target of a natural-language edit before applying it | arxiv:2611.29225 (IteraSong App. A: 3 target-binding errors caused 12 downstream failures) | duplicate | MG-594 context actions and MG-453 region instructions take the target from the selection or explicit bars, not from free text; the MCP-only residue belongs to theme B |
| D | Soft-prior semantic sliders over a generative model's sampling distribution | doi:10.1145/3313831.3376739 (Louie et al. 2020, Soft Priors) | C1 | needs a neural generative model's note distribution; D-03 keeps the measurable part with native generators |
| D | Catchiness classifier to pre-filter generated melodies before curation | arxiv:2010.05388 (Huang et al. 2020, Sec. 4.3 Two-stage curation) | C1 | requires a trained music classifier |
| D | In-DAW plugin or REAPER script integration of the generator | doi:10.5281/zenodo.10265291 (Malandro 2023, App. C) | C6 | needs a third-party SDK or host download (owner decision); the shipped model is trained (C1); D-01 gives the round trip through standard MIDI files instead |
| D | Haptic waveform or force-feedback device support | doi:10.1007/s12193-016-0217-8 (Metatla et al. 2016, Sec. 3.4.3) | C6 | depends on special hardware and human validation; D-06 keeps sonification and standard MIDI controllers |
| D | Mandatory local-LLM rewrite of every prompt for privacy | doi:10.18653/v1/2025.findings-acl.1343 (Ngong et al. 2025, Sec. 4 Implementation and Evaluation) | C2 | would make local Qwen required; D-05 is rule-based with the model rewrite only as an optional arm |

### Already handed to engineering as chores (not re-proposed)

| Part | From | Chore branch | What stays in the ranked direction |
|---|---|---|---|
| Wizard Complexity and Creativity sliders not read by the request builder | D-03 | chore/wizard-steering-sliders | OPP-15 keeps the control-effect registry, the dose-response sweep and the tooltip disclosure |
| Calibration held-out pieces that are transposition twins of calibration pieces (regroup) | C-06 | chore/calibration-split-v2 | OPP-17 keeps the general split-leakage check and its wiring into fold and holdout freezes |
| Prompt-kit text calling DEVELOPMENT recorded but not generated | A-06 (theme A side finding) | chore/prompt-kit-keywords | OPP-03 keeps per-occurrence development bands and the album motif plan |

### RP-176 re-read notes: triage of all 60

Source: section Handed to RP-177 of docs/lab/paper/archive/reread-audit/reread-summary.md and the `engineering_opportunities`
arrays of docs/lab/paper/archive/reread-audit/reread-C01.json .. reread-C20.json (re-scanned at merge time, all 20 present).
A note is a pointer, not a source: it became its own entry only when two of its works were read at the
locator in the cached full text, a code gap was found at a real path:line and an offline test exists.

| Note | Title | Verdict | Reason |
|---|---|---|---|
| C01-0 | Per-field adherence report after each compile | rejected: duplicate | R6-007 scores plan vs brief and score vs plan per field |
| C01-1 | Brief-to-plan fidelity check with exposed sub-translations | merged into OPP-16 | the obligation list is the exposed brief-to-field mapping |
| C01-2 | Abstain with a trace instead of delivering unchecked output | merged into OPP-04 | task status claimed, not met with failed claims listed |
| C02-0 | Localized, preservation-aware counterexamples in MGL repair turns | merged into OPP-01 | conflict JSON; MGL text diagnostics are R6-170 and R6-175 |
| C02-1 | Phrase-end marking diagnostic for rendered sections | merged into OPP-11 | engine side in OPP-11; the checker is R6-217 and R6-014 |
| C02-2 | Named motif-development operations in plans | merged into OPP-03 | per-occurrence transform with a similarity band |
| C03-0 | Hard versus soft rule report per engine strategy | merged into OPP-01 | each named constraint labelled hard or soft |
| C03-1 | Adherence report by number of simultaneous constraints | merged into OPP-16 | open_obligations gives k per request |
| C03-2 | Seed spread with every engine comparison | merged into OPP-25 | same works already cited; R6-005 and R6-050 measure seed variance |
| C04-0 | Declare per-role track and bar scopes before parallel role edits | rejected: duplicate | R6-029 declared commit scope refuses out-of-scope changes |
| C04-1 | Harness-checked interface commitments between roles | rejected: duplicate | role context is artifact-only (theme B rejection, AECP); R6-017 re-checks brief constraints |
| C04-2 | Gate critic feedback on a deterministic verifier | merged into OPP-04 | critic diffs use the same claim check; R6-159 marks unsupported commentary |
| C05-0 | Measure-then-claim rule for diagnosis and completion claims | merged into OPP-04 | same source (arxiv:2611.10063) already cited |
| C05-1 | Typed, localized counterexamples in MGL repair feedback | merged into OPP-01 | see C02-0 |
| C05-2 | Replay to a localized trace node instead of full reruns | rejected: duplicate | R6-037 located repair, R6-185 operator replay, R6-009 plan replay |
| C06-0 | Preservation re-check before accepting any revision | rejected: duplicate | R6-017 refuses a revision that breaks a satisfied constraint |
| C06-1 | Typed, localized violation feedback in plan repair turns | merged into OPP-01 | see C02-0 |
| C06-2 | Round cap with keep-best and a fresh-sample fallback | rejected: duplicate | R6-037 round limit and resample, R6-092 best-so-far, R6-097 comparison |
| C07-0 | Measure false refusals of the whole-head stale check | rejected: duplicate (strengthens R6-225) | R6-225 stale-but-non-conflicting class and E06 lock grain (R6-031) |
| C07-1 | Refusal reason codes classified by stage | rejected: duplicate | R6-094 process-fault taxonomy (lock refusal, stale revision) and R6-061 exit codes |
| C07-2 | Hierarchical lock with intention marks for section notes | rejected: duplicate | R6-029 note-level section locks |
| C08-0 | MIDI roundtrip report separating onsets and pitches from durations, metre, tempo | rejected: duplicate (strengthens R6-028) | R6-028 compares notes, tempo and metre maps |
| C08-1 | Do not write default key or tempo meta events the song does not define | promoted: OPP-14 | both works read at the locator by the lead; gap at src/midi/smf.cpp line 312; offline fixture test |
| C08-2 | Per-category canonical diff counts | merged into OPP-18 | candidate diff categories in the DAW round trip |
| C09-0 | Crash-point enumeration test for workspace commits | rejected: single source | one work only; nearest R6-077 kill-point census and the MG fault-injection tests |
| C09-1 | Alternative versions as command lists over a frozen base | rejected: duplicate | selective merge of draft branches exists (src/workspace/selective_merge.cpp, extended by R6-029) |
| C09-2 | Machine-readable table descriptor inside the portable archive | rejected: gap not verified | no code gap located in this pass; nearest R6-023 data-only renders; kept as a backlog note |
| C10-0 | Tool-time destination allowlist with strict host matching and redirect refusal | rejected: already implemented | redirects are never followed (src/qt/llm.cpp line 68, refusal net.redirect at line 146); host audit is R6-047 |
| C10-1 | Route requests that carry user free text to the local model first | merged into OPP-09 | optional local-Qwen arm only; mandatory routing fails C2 |
| C10-2 | Fix each role's tool set before untrusted tool results are read | rejected: gap not verified | per-role curated subsets exist; per-task narrowing not located in code this pass; nearest R6-113, R6-065 |
| C11-0 | Multi-prompt variants per cell in matched provider runs | rejected: research method | an experiment-design rule for the R6-002 runner entries, not a product change |
| C11-1 | Record the provider-native effort parameter and served model per call | merged into OPP-26 | effort column; served model id is R6-044 |
| C11-2 | Typed failure categories with first-attempt and completion rates | rejected: duplicate | R6-094 failure taxonomy with codes |
| C12-0 | Report the cap-truncation rate per model and task | rejected: duplicate | R6-045 cap-hit counters per call class |
| C12-1 | Host-side growth cap on retained tool returns | rejected: duplicate | R6-047 turn cap on tool-result text and R6-117 loop-limit probes |
| C12-2 | Verify completion against workspace state, not the model's claim | merged into OPP-04 | same source already cited; R6-092 re-checks a finished loop |
| C13-0 | Report metric comparisons with sample budget and seed intervals | merged into OPP-07 and OPP-25 | n per side in compare-sets; seed intervals in noise-aware compare |
| C13-1 | Corpus-matched reference bands per genre preset | rejected: duplicate | R6-049 human-referenced bands |
| C13-2 | Diversity guard on metric-driven selection | rejected: duplicate | R6-095 diversity-preserving selection |
| C14-0 | Explicit failure policy for unknown objective values | rejected: duplicate | R6-010 one unknown policy with missingness rate |
| C14-1 | Per-pair objective conflict report before Pareto filtering | rejected: duplicate | R6-010 Kendall tau and front size |
| C14-2 | One-elite-per-cell archive over musical descriptors | rejected: duplicate | QD grid exists (MG-279) and R6-011 exposes it |
| C15-0 | Chord-tone ratio judged against a human reference band | rejected: duplicate | R6-049 bands |
| C15-1 | Part-crossing and inter-part pitch-distance metrics | rejected: duplicate | R6-216 voice-crossing checker; single source |
| C15-2 | Theme recurrence measured on tagged themes | merged into OPP-03 | occurrence tags |
| C16-0 | Tempo-conditioned swing and downbeat-delay reference ranges | rejected: single source | one work only; style default change |
| C16-1 | Cross-part metrics with a shuffled-pairing baseline | merged into OPP-07 | shuffled-pairing control in the sensitivity profile |
| C16-2 | Explicit velocity and microtiming offset layer | rejected: single source | one work only; nearest R6-015 parameter integrity |
| C17-0 | Optional style-relative section-boundary cadence check | merged into OPP-11 | telos option; checker is R6-217 |
| C17-1 | Bounded recurrence target with a late-song predictability guard | merged into OPP-12 | late_low_ic_share; bound is R6-012 |
| C17-2 | Bar-level re-ranking of candidates toward a tension curve | merged into OPP-20 | objective option; trained model not adopted (C1) |
| C18-0 | Album timbre-consistency metric against a same-artist baseline | rejected: duplicate | R6-056 palette checks |
| C18-1 | Order-coherence check with an empirical shuffle distribution | rejected: duplicate | R6-056 shuffle percentile and R6-101 sequencing |
| C18-2 | Duplication screen that states its recall at fixed precision | rejected: duplicate (strengthens R6-105) | R6-105 calibrates recall and false flags |
| C19-0 | Per-revision provenance diff between song revisions | rejected: duplicate | R6-003 per-revision engine version and R6-009 per-track mismatch report |
| C19-1 | Transformation-robustness fixtures for the similarity screen | rejected: duplicate (strengthens R6-219) | R6-018 planted copies and R6-219 representations |
| C19-2 | Datasheet-style origin record for reference and licence labels | merged into OPP-08 | declarations in the authorship sidecar |
| C20-0 | Checksum-validated loading of fixtures and reference data | rejected: duplicate | R6-002 fixture-set hash and refusal, R6-220 loader, R6-245 sealed holdout |
| C20-1 | Strip embedded timestamps from exported artifacts | rejected: single source | one work only; nearest R6-079 deterministic bundle |
| C20-2 | Environment manifest in every run record | rejected: duplicate | R6-002 run manifest and R6-003 build provenance |

## Verification (T013)

- Checker: `python -I docs/lab/eng-support/tools/check_opportunities.py docs/lab/eng-support/opportunities.md` exits 0:
  entries=26, new_entries=26, source_lines=70, quotes=76, r6_refs=557, path_refs=80, handoff_tasks=8, failures=0.
- Code-gap spot checks (tree 8bcfcbb1, lines opened by the lead):
  1. `src/generators/song.cpp:183` (OPP-11): the endCadence assignment gives Half only to build and rise; every other
     non-final section, prechorus included, gets Authentic. Confirmed.
  2. `src/gui/panels.cpp:175` (OPP-15): CompositionWizard::request() fills genre, tempo, key, duration and instruments
     only (lines 176-182); the sliders are not read. Confirmed.
  3. `src/mcp/song_workspace_tools.cpp:106` (OPP-23): propose() reads base_revision and the score but no operation
     key (lines 106-112). Confirmed.
  Also opened: `src/analysis/calibration.cpp:210` (OPP-17, split by v % 4 == 3) and `src/midi/smf.cpp:312` (OPP-14,
  unconditional key event). Both confirmed.
- Source-locator spot checks (cached full text, pdftotext):
  1. arxiv:2608.12426 (OPP-02, OPP-16), abstract PDF p.1: 41% per constraint at k=8 gives 5.7% all satisfied, and
     pre-generation planning does not move the threshold. Confirmed.
  2. arxiv:2611.10063 (OPP-04), abstract PDF p.1: 98% claimed completion, 14.1% silently wrong, 3.2% under
     measure-then-claim, claim precision 64% to 96%, ablation attributes it to the claim contract. Confirmed.
  3. doi:10.30535/mto.28.3.8 (OPP-11), paragraphs [0.1] and [1.1]: tonic in the verse, pre-dominant to dominant in
     the prechorus, cadential arrival on tonic at the start of the chorus. Confirmed.
  Also read for OPP-14: Raffel and Ellis 2016 Sec 2.4 (PDF p.3) and Table 1 (PDF p.5); MusPy Sec 4 and Fig. 6
  (PDF p.4). Confirmed.

## Engineering handoff

Top 8 by score, as backlog task briefs (first raised for Round 7), ready for the research lead to send to the engineering session.
Placement was a proposal until the owner started Round 7; each brief now stays a backlog proposal. Every brief is offline and agent-completable.

### 1. OPP-01 (score 3.00)
Task: Minimal conflict sets for infeasible musical constraint requests (QuickXplain over engine constraints)
- Finding: an infeasible melody.constrained or engine request returns one search.infeasible string, so Claude, Qwen
  or a script can only guess what to relax. QuickXplain returns an irreducible conflicting subset with few oracle
  calls, and localized counterexamples raised LLM repair success in StruSpec.
- Evidence: doi:10.1007/s10462-022-10149-w (Sec 4); doi:10.31224/7995 (Table 4, PDF p.9-11); arxiv:2402.08115
  (Sec 5.2, Table 1, red-team); code `src/generators/melody_search.cpp:19`, `src/mcp/melody_tools.cpp:203`.
- Proposed change: name every constraint of a request (hard or soft); on infeasibility run QuickXplain over the
  existing feasible oracle and return the conflict set with JSON pointers plus single-constraint relaxations, on MCP,
  the studio CLI and the in-app tool loop; nothing applied automatically.
- Acceptance test: core.r7_conflict_set on 150 planted infeasible problems: 100% of sets infeasible and irreducible,
  equal to the unique planted conflict in 100%, each relaxation alone restores feasibility, under 1 s with up to 64
  constraints; feasible-problem goldens unchanged.
- Size: M. Suggested placement: backlog proposal (first raised for Round 7).

### 2. OPP-02 (score 2.85)
Task: Harmony-relative abstract melody for MGL themes (chord, colour, approach and scale categories realised by the solver)
- Finding: MGL themes are absolute pitches that ignore chord changes, and FOLLOW HARMONY appears in 0 of 183 recorded
  plans. Category melodies (Keller and Morrison) fit any progression, and CSE shows that only raising per-constraint
  reliability helps, which moving chord fit to the solver does.
- Evidence: doi:10.5281/zenodo.849479 (Sec X-XI); doi:10.1023/a:1009897225381 (Sec 2.3); arxiv:2608.12426 (abstract);
  doi:10.31224/7995 (abstract); code `src/mgl/parser.cpp:20`, `src/orchestration/prompt_kit.cpp:205`.
- Proposed change: an optional DEGREES theme item (C, L, A, S, X, R with contour hints) realised per statement over
  the sounding chords by the MG-222 solver; decompile, lint, guide and examples; MGL version bump.
- Acceptance test: core.r7_mgl_degrees: 50-theme round trip 100%; over 200 seeded realisations on 20 progressions,
  100% of C slots are chord tones, 100% of A slots resolve, 0 leaps beyond the limit; chord fit >= 0.9 on two
  progressions; existing documents keep their hashes.
- Size: L (parts: grammar and schema, 3 h; realisation and decompile, 3 h; lint, guide, examples, 1 h).
  Suggested placement: backlog proposal (first raised for Round 7).

### 3. OPP-03 (score 2.85)
Task: Similarity-banded motif development plans across sections and album tracks
- Finding: DEVELOPMENT transforms every second statement with one fixed transform and the album bible has no motif
  plan, while red-team works show models copy or mistime themes. Round 6 measured development after the fact but
  never planned it.
- Evidence: bhandari2024-motifs-W4395093993 (Sec 5, red-team); doi:10.1109/tmm.2022.3161851 (Sec VII);
  zhou2024-can-W4401306660 (Sec 1, red-team); doi:10.14746/ism.2021.21.4 (p.5); code `src/mgl/compiler.cpp:464`,
  `include/midigenesis/composer/album.h:70`.
- Proposed change: MGL DEVELOP per section with a target similarity band, realised by choosing among existing
  transforms under one frozen measure, misses reported as declared_not_realised; album bible motif_plan compiled into
  track plans; occurrence tags so recurrence is measurable (guide-text fix is the separate chore).
- Acceptance test: core.r7_develop_bands and core.r7_album_motif_plan: >= 90% of planned occurrences inside their
  band over 40 plans x 5 seeds, 0 silent misses, baseline hit rate reported; motif map finds >= 90% of planned cells.
- Size: L (parts: syntax and band realisation, 3 h; album plan, 2 h; example and tests, 1 h).
  Suggested placement: backlog proposal (first raised for Round 7).

### 4. OPP-04 (score 2.85)
Task: Measure-then-claim contract for role results and critic diffs
- Finding: role results carry free-text summaries and the critic diff's expected effect is only length-checked, so a
  claimed improvement is never measured. Enforcing measure-then-claim cut silent failures from 14.1% to 3.2%, and LLM
  judges cannot detect false success.
- Evidence: arxiv:2611.10063 (abstract, ablation); arxiv:2606.09863 (abstract); arxiv:2503.13657 (Fig. 1); code
  `src/orchestration/result_ingestion.cpp:259`, `src/orchestration/prompt_kit.cpp:610`.
- Proposed change: an optional claims array from a closed vocabulary of measurable properties; the ingester applies
  the patch to a scratch copy, measures each claim and labels it met, missed or unmeasurable; tasks with a missed
  claim show claimed, not met; claim precision per provider and role in the audit.
- Acceptance test: 40 planted mock results (20 truthful, 20 with one false claim) labelled exactly as the answer key
  (0 false met, 0 false missed); unmeasurable claims counted; a fully missed result is never shown as done.
- Size: L (parts: vocabulary, schema and measurement, 3 h; view labels, status and audit counters, 3 h).
  Suggested placement: backlog proposal (first raised for Round 7).

### 5. OPP-05 (score 2.85)
Task: Held-out audit metrics withheld from every optimising loop, with a gap report
- Finding: every registered metric is visible to evaluate.metrics callers and campaign composites, so the metrics
  that judge a loop are the ones it can optimise. Hidden tests cut agent cheating to near zero, and single-evaluator
  optimisation degraded independent evaluators in a red-team study.
- Evidence: arxiv:2510.20270 (Sec 5, Fig. 7); arxiv:2610.03589 (Sec 5.1, red-team); doi:10.1007/s00521-018-3849-7
  (Sec 2.2.2); code `src/mcp/evaluation_tools.cpp:270`, `src/evolution/campaign.cpp:160`.
- Proposed change: an exposure field on the metric card (optimisable or audit), a frozen seeded audit set, loop-facing
  surfaces return mcp.evaluate.withheld for audit ids, and every optimising run appends a gap report.
- Acceptance test: governance census finds 0 audit ids reachable from role subsets and loop objectives; a mock
  request for an audit id gets mcp.evaluate.withheld; studio analyze still lists all metrics; gap report complete and
  byte-identical on rerun; audit-set hash matches.
- Size: L (parts: card field, audit set and filtering, 3 h; gap report, 3 h). Suggested placement: backlog
  proposal (first raised for Round 7).

### 6. OPP-06 (score 2.65)
Task: Phrase and section structure by minimum description length, scored against the plan
- Finding: form metrics reduce the self-similarity matrix to scalars and structure adherence matches declared sections
  by order, so no product analyzer says whether the realised phrase structure matches the plan. Dai et al. recover
  phrase labels with 92% agreement to human labels by description length.
- Evidence: arxiv:2010.07518 (Sec 3.1, 3.3); arxiv:2209.00182 (Sec 3.3); url:colinraffel.com/publications/ismir2014mir_eval.pdf (Sec 3.4);
  code `src/analysis/metric_form.cpp:116`, `src/analysis/structure_adherence.cpp:1`.
- Proposed change: detectStructure in mg_core (phrase pairs, smallest structure description, sections from
  separators) with boundary F, pairwise label F and conditional entropy against the declared plan; read-only via
  studio analyze and score.sections.
- Acceptance test: 50 seeded songs per planted form: labelling equal up to renaming in >= 45 of 50, boundary F 1.0 on
  exact repeats, no repeated letter in >= 45 of 50 through-composed songs, label F matches a reference within 1e-12.
- Size: L (parts: search and selection, 3 h; agreement scores and exposure, 3 h). Suggested placement: backlog proposal
  (first raised for Round 7).

### 7. OPP-07 (score 2.65)
Task: Set-versus-set comparison that states its sample size and what it can detect
- Finding: the product compares two pieces but never two sets, and a kernel-metric study shows a distance must state
  its sample budget and the changes it detects at that budget. A red-team study found set-level KLD and overlap area
  ranked models as listeners did.
- Evidence: doi:10.1007/s00521-018-3849-7 (Sec 3.4); arxiv:2610.34477 (abstract, Sec 1); arxiv:2511.07268 (Sec 3.1,
  Table 1, red-team); code `include/midigenesis/analysis/diversity.h:99`.
- Proposed change: compareSets in mg_core and studio compare-sets: per-metric overlap area and KLD, one permutation
  two-sample test, a sensitivity profile from planted shift, contraction and duplication at the user's n, and a
  shuffled-pairing control for cross-part metrics; n always printed; never labels a single song.
- Acceptance test: same-engine seed batches give p >= 0.05 in >= 93 of 100 splits; planted 50% contraction detected in
  >= 80 of 100 at n = 24; overlap of a set with itself is 1 within 1e-9; schema test fails without n.
- Size: L (parts: statistics in mg_core, 3 h; sensitivity profile and command, 3 h). Suggested placement: backlog proposal
  (first raised for Round 7).

### 8. OPP-08 (score 2.65)
Task: Note-level authorship ledger per track and section, in the studio and the export
- Finding: proposals and revisions carry author kinds, but nothing says which notes of the current song came from the
  person, Claude, Qwen, an engine or a mock after promotions and edits. Co-creation studies report ownership and
  per-component authorship as outcomes, and provenance requirements ask for element-level origin.
- Evidence: arxiv:2010.05388 (Fig. 1, Sec 4); doi:10.1145/3313831.3376739 (ownership results); doi:10.1007/s10723-006-9055-3
  (Sec 4.2.2); code `include/midigenesis/core/score.h:18`.
- Proposed change: a Qt-free walk of the first-parent revision history attributing each note (by StableId) to its
  creating and modifying revisions; studio provenance authorship JSON; opt-in authorship sidecar in package export with
  reference and licence declarations; a noncolor piano-roll overlay with a text summary.
- Acceptance test: a scripted history fixture gives the answer-key label for 100% of notes; shares sum to 1 within
  1e-9; mock and replay notes never labelled as a model; byte-identical output; planted secret and prompt text absent
  from the sidecar.
- Size: L (parts: core attribution, CLI and sidecar, overlay; each M). Suggested placement: backlog proposal (first raised for Round 7).
