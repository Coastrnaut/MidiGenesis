# Adversarial program-committee review: "MidiGenesis: LLM Plans Compiled by Deterministic Engines, a Transactional Song Workspace, and Seven Preregistered Offline Tests"

Dated review record (2026-12-03) of the RP-034 draft of `manuscript.md`. Reviewer stance: hostile but fair,
computational-systems venue. Numbers were recomputed from the raw outputs of run1, and three
checks re-ran the pinned binary offline (nothing else was executed); line numbers (l.) refer to that draft.
Status: answered in the revision at aee01525 (all 8 must-fix items, M5 by narrowing the claim; 11 of 14 should-fix items,
with S3, S6 and S14 partly done and the remainder disclosed); see [reviews.md](reviews.md). The adversarial X4 cases
remained future work. One finding was itself corrected: the X5 losses are not silent (N3, M2), because the decompiler
emits `mgl.decompile.overlap` with exact counts and the run log had truncated it.

Full text (matching numbers, statistics-code audit, citation fixes, reproduction notes): this path on branch
`research/paper` at 85a6ad01b.

---

## 1. Recommendation

**Weak reject.**

Justification:
1. **No experiment tests the titled contribution.** Every X experiment ran on the offline path (l.22-23, l.412-413,
   l.741-742). The title and abstract lead with "LLM plans". The confirmatory evidence covers the deterministic
   substrate only.
2. **The raw data contradict four headline interpretations:**
   - X2 "ceiling": the prose arm realised the requested genre in only 6 of 24 briefs (M1).
   - X5 "losses were reported": the note-event losses are silent drops of overlapping same-pitch notes (M2;
     corrected, see the status at the top).
   - X7 "composite depended strongly on its weights": the composite's weights were never varied, and the headline
     fraction equals the random-ranking expectation (M3).
   - X3 "three-step function": an artefact of mapping fractional levels onto an integer parameter that is silently
     truncated (M4).
3. **X4 is near-tautological for two of its three fault classes** and has no actor dimension. It therefore does not
   test "locks for AI-proposed edits", which is the novelty claim (M5).

If M1-M8 below are fixed, and the scope is honestly retitled as a systems and reproducibility paper about a
deterministic substrate for LLM composition, it could become a borderline or weak accept at a tools track. It is not
an ISMIR full paper without at least one provider arm.

**Count: 8 must-fix items, 14 should-fix items.**

---

## 2. Numeric verification (task 1)

### 2.1 Numbers that match the raw outputs

No arithmetic mismatches were found: every count, interval and p-value in the abstract and §5 reproduces from the raw
files. The problems are in how the numbers are read.

### 2.2 Mismatches between the manuscript and the data (interpretive, but each is a factual error)

| # | Location | Manuscript says | Data show |
|---|---|---|---|
| N1 | l.495, l.727, deviations.md item 6 | "The offline parser fully reads the template prose" | The prose arm realised the requested preset in **6 of 24** briefs. In the other 18 the project metadata says `preset: progressive_trance`; for example B01 "Jig ..." gives progressive_trance with `drums_four_on_floor`. The structured arm got 24 of 24. |
| N2 | l.588-589, l.743, l.401-403 | X4-X7 material spans "24 genre presets" | 19 of the 24 prose-arm seed-1 projects are progressive_trance (18 fallbacks plus B12). The composite profile in 190 of 240 X7 analyses is `progressive_trance`. |
| N3 | Abstract l.32-33; l.552-556; conclusion l.819 | "The losses were reported by the decompiler", "not silent" | The lost note events are overlapping same-pitch notes, dropped with no diagnostic. 02_long_watch loses 16 PAD notes; all 16 overlap a longer note of the same pitch. Across five generated projects, 871 of 875 lost events (B01 299/302, B02 114/114, B08 58/58, B12 156/156, B23 244/245) are of this kind. No events were added. The decompiler notes cover metadata, chord-symbol splits and renames, not these drops. (Corrected: the drops are reported; see the status at the top.) |
| N4 | l.552-553 | The 02_long_watch exception is caused by 4 recorded engine tracks kept as explicit notes | 01_ignition gets the same "5 recorded engine(s) are not re-run; their notes are kept exactly" note and is identical, so this does not explain the difference. The cause is N3. |
| N5 | l.554-555 | Chord splits are a reported kind of loss | B21 reports 3 chord splits and is identical. Chord splits act on chord symbols, not note events. |
| N6 | Abstract l.37-38; l.602-603, l.607-608; l.822-823 | "the composite ranking depended strongly on its weights (median τ 0.42)" | `x567_run.py` l.201-205 correlates the **fixed** composite (a genre weight profile over the analyzer's metrics, `src/cli/main.cpp` l.194-197) with random weightings of **five different** objectives. The composite's weights were never varied. For reference: two random weightings of the same five objectives agree at median τ 0.56, and the composite against equal weights gives τ 0.47. |
| N7 | Abstract l.37; l.600-601, l.607-608 | "0.68 of non-dominated candidates fell outside the composite top three", read as the scalar discarding trade-offs | Under **any** ranking that is random with respect to dominance, the expected fraction outside the top 3 is 3/10 subtracted from 1, that is **0.70**, whatever the ND count. A permutation null over the observed ND counts has mean 0.700 (95% 0.663-0.737); P(null ≤ 0.680) = 0.14. The mechanical floor (the top 3 all ND) is 0.59. The composite is therefore indistinguishable from a random ranking on this endpoint. |
| N8 | Abstract l.28; l.506-509; l.820-821 ("three-step switch") | `density` behaves as a 3-level step function | `catalog contour_arch` gives `param=density min=1 max=4 default=2`. Levels 0.2-0.8 map to 1.6, 2.2, 2.8 and 3.4. Preview hashes show 1 = 1.6, 2 = 2.2 = 2.8 = 2.99, 3 = 3.4, and 4 is distinct. The parameter has 4 integer levels, the mapping never sampled 4, and the "step" is silent truncation, which §3.3 l.271-272 itself reports from the lab sweep. `energy` is likewise identical at 0.2, 0.4 and 0.5 for drums_rock. |

---

## 3. Statistics code and preregistration conformance (task 2)

### 3.1 `exp/stats.py`

The implemented functions were judged correct. Missing: the preregistered Newcombe interval for differences of
proportions, with no function and no reported interval (an undisclosed omission, S2). Caveat: the signed-rank effect size
r = −1.00 for phrase development hides 5 of 24 unchanged pieces, because zeros are dropped (S13). The
bootstrap is clustered only because callers pass one value per brief.

### 3.2 Analysis scripts vs `preregistration.json`: undisclosed deviations

| # | Preregistered | Done | Disclosed? |
|---|---|---|---|
| D1 | X5 question: "compile → decompile → compile, **and MIDI export → re-import**"; procedure: compare note events **and tempo/metre maps** | Note events only (`x567_run.py` l.107-113). No MIDI re-import; no tempo or metre map comparison. | **No** |
| D2 | X5 secondary: "categories of reported unsupported semantics" | Kept as a 300-character tail of stdout and stderr (l.113), so the messages are truncated (visible in the rows) and never categorised or counted | **No** |
| D3 | Effect sizes for proportions: difference with Newcombe interval | Not implemented or reported | **No** |
| D4 | Unit = brief; X4: "Wilson intervals per fault class" | Wilson over 80 cases that cluster in 8 workspaces, with 10 sequential, state-dependent cases each. The clustered 8/8 lower bound is 0.68, not 0.95. | **No** |
| D5 | X4 procedure: "10 syntactically valid but semantically invalid patches" | 56 of 80 are out-of-range field values (pitch 128 or −1, velocity 0 or 128, duration ≤ 0, start < 0), refused by the JSON score reader as `ws.command.param`. These are schema or range checks, not semantic faults. | Partly (deviation 7 names the codes, not the construct shift) |
| D6 | X4 design frozen before the run | `x4_run.py` (fixed class order control→stale→invalid→locked, invalid type list, lock-setup rule) was first committed in dae20ac6, after `attempts_x4.jsonl` was written (23:53 local, commit 23:56). The preregistration names no fault types and no order. | Partly (deviation 7 says "fixed ... before the run", but there is no timestamped artefact) |
| D7 | "Each command is logged" (§4.6 l.459; `common.run`) | `x567_run.py` `analyze()` l.31-44 runs `analyze` twice: once logged with the output truncated to 400 characters, then again **unlogged** with its return code unchecked. All X6 and X7 values come from those 360 unlogged runs. | **No** |
| D8 | X6 "should drop" list includes accent alignment | A rhythm metric cannot change under a pitch shuffle, and MG-287 had already reported it "unchanged as expected" (baseline.md §4.2). This is the same design error the paper admits for interval entropy, but it is not called one. | **No** (only interval entropy is labelled a preregistration error, l.582-583, l.717-718) |
| D9 | X3: `--param density=L` at L ∈ {0.2..0.8} | Mapped onto the [min, max] range | Yes (deviation 2), but its consequence (integer truncation, level 4 never sampled) is not disclosed (N8) |
| D10 | "Preregistered" | Internal: the preregistration was git-committed at 8e671c2c (04:36 UTC), 11 minutes before the first run (04:47 UTC); no third-party registry | Not stated as internal (S1) |

The design flaws in the preregistration itself (disclosed only as "ceiling"):
- In `briefs.py` l.36 the brief's metre **is** the preset's metre, so the structured arm's metre is satisfied by
  construction.
- Tempo and key reach the structured arm as flags, so they are also satisfied by construction.
- The only attribute that could separate the arms, genre, was not a scored constraint (N1).

---

## 4. Attacks on each contribution and claim (task 3)

### Contribution 1: system description (l.71-73)

- **Fair.** The status vocabulary (l.211-216) is good practice.
- **Weakness:** five headline counts (110 metrics, 66 operators, 5 crossovers, 108 templates, 70 MCP tools) come from
  an unpinned binary with uncommitted edits (l.223-226, l.776-781). The abstract repeats "110 symbolic metrics"
  (l.17) without that caveat, and the CLI reaches only 39 of them.
- A systems venue will also expect latency, project size, memory and build footprint numbers. There are none.

### Contribution 2: seven preregistered experiments (l.74-76)

- **X1 (determinism).** Re-running a seeded single-threaded program on the same machine, binary and working tree
  seconds later is the weakest possible determinism test. Nothing was perturbed: no other working directory,
  environment, locale, thread count, build directory or second machine. The paper scopes this correctly (l.477-478),
  but the contribution and conclusion lean on it as a differentiator (l.80-81, l.818). "3 distinct outputs" only shows
  that the hashes differ, not by how much.
- **X2 (adherence).** This is circular in two ways.
  - The briefs are built from the system's own preset display names and metres and parsed by the system's own
    parser. Template prose was guaranteed to be easy.
  - The one attribute that discriminates the arms (genre) was not scored, and the data show a large failure there
    (N1).
  - The ceiling is a design artefact, not a finding. The relabelling "Our template briefs could not separate the
    arms" (l.27) is false: the arms differ on genre 6/24 vs 24/24, exact McNemar with b = 18, c = 0 gives
    p ≈ 7.6e-6 (exploratory, not preregistered).
- **X3 (parameter control).**
  - The density result is a measurement artefact (N8).
  - The ρ ≥ 0.8 endpoint ignores magnitude. drums_ambient_pulse "passes" with a change of 0.125 notes per bar (2%),
    while drums_four_on_floor "fails" with a change of 2 notes per bar.
  - n = 6 strategies per parameter. Isolated 8-bar previews are not songs.
- **X4 (edit safety).** See §4.1 below. This is the most over-sold result.
- **X5 (roundtrip).**
  - The MGL-fixture result mostly tests explicit-note serialisation: the decompiler writes recorded engine output back
    as explicit notes ("their notes are kept exactly").
  - "Near lossless for plans the system writes" (l.554-555) is thus close to "notes in, notes out".
  - The fixtures were written by the research session (Claude Code), not the product's provider path.
  - The engine-project losses are silent (N3; corrected, see the status at the top).
- **X6 (metric validity).**
  - Of the 8 metrics, 2 were misassigned by design (entropy, accent alignment; D8) and 1 was unmeasurable. The honest
    statement is "5 of 5 testable pitch metrics passed".
  - A within-track pitch shuffle is a blunt manipulation. Passing it is a low bar, especially for chord-tone ratio on
    engines that snap strong beats to chord tones (baseline.md C03 row). This is circular: the system's own metrics
    are tested on the system's own output.
  - The material is mostly progressive_trance (N2), which undercuts the genre explanation for the disagreement with
    MG-287 (l.588-590).
  - There is no null-perturbation control. The base is analysed from the original file, the perturbations from a
    re-serialised file (`write_project`, sort_keys).
- **X7 (Pareto vs scalar).** Both endpoints are misread (N6, N7). The correlations are medians of 10-point Spearman
  coefficients, whose standard error is about 0.33, so "mild conflict ... -0.22" (l.604-605) cannot be told apart
  from zero.

### Contribution 3: negative results (l.77-78)

- Good and appropriately separated.
- MG-286's "opposite to H2" result has the same circularity: the critique fitness includes two metrics later found
  gameable (l.636). Say so where the result is reported.

### Contribution 4: closest-work comparison (l.79-87)

- **Bullet 1 (LLM-authored typed plan, deterministic engines, tested byte-identical reproduction).**
  - No LLM authored anything in X1 through the product. The tested path is the offline parser plus research-authored
    fixtures. The bullet joins an untested property (LLM authorship) to a tested one.
  - Byte-identical replay of a seeded procedural generator is a generic property, not a differentiator.
  - Table 1's column "Deterministic compile of LLM output: No" for ComposerX, CoComposer and ChatMusician is
    misleading: ABC → MIDI conversion is deterministic too. The real difference is that MGL compilation runs
    *generative* seeded engines. Rename the column, for example "LLM output expanded by seeded generative engines".
  - The design category "LLM writes code in a music DSL that a deterministic interpreter renders" (live-coding or
    music21-style code generation) is not examined at all. It is arguably the closest prior design and must be
    searched.
- **Bullet 2 (locks plus stale refusal for AI-proposed edits).**
  - X4 has no AI actor and no actor or permission dimension (§4.1).
  - SeraEdit, read as abstract only, may cover the stale case (l.82-83, l.155-156). It also reports a false-refusal
    trade-off that this paper lacks (l.766-767).
  - IteraSong already has revisions, validation and rollback with safety numbers. The increment is locks and a
    stale-token check: standard OCC and locking from 1976-1995 applied to a new domain.
- **Bullet 3 (construct-validity tests with failures reported).**
  - Plausible, but Libretto checks redundancy and genre signal (l.163-165).
  - Perturbation tests of symbolic metrics are not new in the evaluation literature (Yang and Lerch 2020; Lerch et al.
    2025 are cited for related points).
  - Claim "we did not find ... among eleven works", which the paper does, and drop novelty language elsewhere.
- **Unread works.** M6(GPT)3 (unread, l.180-181, flagged "must be checked before submission"), SeraEdit (abstract
  only) and MusicAgent (4 pages skimmed). Novelty statements cannot go to review with these open.

### 4.1 X4 in detail

1. **Stale.** Every stale edit is a whole older score plus one velocity change, sent with the older token
   (`x4_run.py` l.209-222). It would also revert every intervening commit, so any check (token equality or content
   comparison) refuses it. There is no stale-but-non-conflicting case, and no false-refusal case. In effect this
   tests one comparison.
2. **Locked.** The lock is a field (`locked: true`) inside the submitted whole score (l.246, l.256-258). Missing
   adversarial cases:
   - a commit that clears the lock flag and edits in the same request;
   - a `lock_change` commit from a non-person actor;
   - a commit that edits an unlocked track while another track is locked.

   All controls ran **before** any lock existed (fixed class order, l.197-207), so lock granularity and false refusal
   are untested. All commits come from one CLI principal, so "AI-proposed" is untested.
3. **Invalid.** 70% of cases are field-range errors (D5).
4. **Dependence.** Cases are sequential within a workspace and the lock set accumulates (41 setups for 80 cases).
   Report per-workspace results or a clustered interval.

---

## 5. Citation audit against `claim-evidence-matrix.csv` (task 4)

All 47 cited groups used counted links of a matching reason, or a listed contrary work. Where the support was weaker than
the sentence, or misplaced:

- **C1** (l.301-303): Liang 2023 and Biderman 2024 are about evaluation standardisation, not the provider layer.
- **C2** (l.479-480): "LLM outputs are not deterministic" holds only for the hosted APIs measured; both links are
  indirect, and Atil 2024 is a preprint.
- **C3** (l.259-261): drops the caveat that structure-graph-conditioned PopMNet was rated below an unconditioned baseline.
- **C4** (l.262-263): only Naruse 2022 is a generator with explicit positions and ablations (the two Dai
  works are corpus analyses); the same work shows that
  repeated phrase labels did not produce similar phrases.
- **C5** (l.254-255): FIGARO (von Rütte) makes no LLM comparison.
- **C6** (l.589-590): the genre explanation of the X6 vs MG-287 disagreement is unsupported (cause unknown), and citing
  it as support for
  C13-R2 is circular.
- **C7** (l.613): Allmendinger 2022 supports the statement it is cited against, and five objectives are not "many" there.
- **C8** (l.719-721): the citations support only the first clause, not the circularity argument.
- **C9** (l.183-184): DeepBach reports the rule-base effort second-hand; weak contrary evidence.
- **C10** (l.137-138): no fix needed; the ComposerX tension is acknowledged.
- **C11** (l.641-642): the over-optimisation evidence concerns strong pressure; MG-287 used 40 random mutations.
- **C12** (l.134-136): the paper's own sources disagree on whether a single GPT-4o scored at or above ComposerX on all
  four axes or on all except PC.

Wider point (S10): 126 of 201 counted links in that draft were indirect, and about 25 works support mechanisms the paper
itself calls design rationale.

## 6. Honesty audit (task 5)

No listening, quality or creativity inference was found, and the blocked arms were clearly tabulated. Failures:

- The conclusion (l.816-819) credits the plan/engine separation with the X1, X4 and X5 results without an ablation.
- The abstract carries four statements the data do not support (ceiling, three-step, losses reported [corrected, see
  the status at the top], weights) and gives
  110 metrics without saying that the binary was unpinned and only 39 are reachable.
- The title leads with LLM plans, but no experiment has an LLM.
- "Preregistered" is internal: git-timestamped 11 minutes before the runs, with the X4 harness committed after the X4 run
  (D6, D10). The deviations log misses D1-D3, D7 and D8.
- P1a (exploratory, post-pin build) is used in the X2 discussion, which mixes evidence classes.
- The fixtures, the analysis and much of the text were produced by an AI research session; the statement saying so was
  still a placeholder.

## 7. Required changes

### Must-fix

- **M1.** X2: report the genre failure (prose 6/24, structured 24/24; post hoc, not preregistered); correct "fully reads"
  and "24 genre presets" (N1, N2).
- **M2.** X5: the losses are silent (N3-N5; corrected, see the status above). Run the MIDI re-import and tempo/metre map comparisons, or disclose them as
  not run (D1, D2).
- **M3.** X7: report the random-ranking expectation (0.70), its null and the floor (0.59) beside 0.68; the composite is
  not distinguishable
  from a random ranking, and its weights were never varied (N6, N7).
- **M4.** X3: the step function is truncation of an integer parameter; continuous control is untested (N8).
- **M5.** X4 and novelty bullet 2: narrow the claim or add the adversarial cases (stale but non-conflicting edit, clearing
  a lock and editing in one request, non-person actor, unlocked-track edits beside a lock, randomised order). Remove
  "AI-proposed"; report 56/80 as schema or range refusals with a clustered interval (D4, D5).
- **M6.** Title, framing and Table 1 must match what was tested; ABC to MIDI is also a deterministic compile.
- **M7.** Close the novelty gaps: read SeraEdit, M6(GPT)3 and MusicAgent in full, and search LLM-written music-DSL code.
- **M8.** Remove the causal attribution in the conclusion.

### Should-fix

- **S1.** Say the preregistration is internal, and that the X4 harness postdates its run (D6, D10).
- **S2.** Add D1-D4 and D7 to the deviations; correct "Each command is logged".
- **S3.** X6: accent alignment is a misassignment (D8); add a null perturbation and a graded degradation.
- **S4.** X7: intervals for the objective correlations; −0.22 on 10 candidates is not distinguishable from zero.
- **S5.** X3: report response magnitudes; one strategy "passes" with +0.125 notes per bar (2%).
- **S6.** X1: no environment perturbation was tried; the 20 MGL fixtures were authored by the research session.
- **S7.** Citation fixes C1-C9 and C11.
- **S8.** 110 metrics is a count from an unpinned binary; 39 are reachable through the pinned CLI.
- **S9.** Name CoComposer's Table 2 as such and reconcile C12.
- **S10.** Cut the citation padding; the provider layer is untested rationale.
- **S11.** State which build each exploratory run used.
- **S12.** X2 design flaw: brief metre equals preset metre by construction, and tempo and key reach the structured arm as
  flags, so only genre and duration could separate the arms.
- **S13.** Report zero differences next to r (5 of 24 unchanged pieces).
- **S14.** Add basic systems numbers (wall time, with 26.8 s for 1,096 commands and 132 s for X4 already logged; project
  sizes; build time).

---

## Round 2 (node checks)

Recorded 2026-12-03 (RP-002 FR-007, T047). The independent per-node checks are the review files
`docs/lab/paper/evidence/literature/review-round*-C##.json`: each was written by a reviewer who did not write the node, and its
`node_review` holds the objections and its closure field (`closure`, `closure_verdict` or `closure_decision`; where a
file has none, the `node_review` verdict) holds the resolution. Each line below names the latest review file with a
`node_review` for that claim and maps its closure to the FR-007 verdict: **pass** = can close now or acceptable as is;
**revise** = can close after the listed fixes; "applied" means the node task was closed in ledger.json after that
review (no further review round was required for the fixes). No node was conceded
as a whole; concessions sit inside the nodes. Ledger state from `ledger.json` on 2026-12-03.

- C01 (RP-118): review-round8-C01.json; no red team needed, remaining fixes are record wording outside the node; **pass**; RP-118 done.
- C02 (RP-119): review-round5-C02.json; can close after W1-W3, W6, W7, W9-W11; **revise**, applied; RP-119 done.
- C03 (RP-120): review-round8-C03.json; can close after the lead re-runs integrate.py; **pass**; RP-120 done (review-round9-C03.json later read one R1 candidate only: partial, not counted).
- C04 (RP-121): review-round6-C04.json; can close now, R6-1..R6-3 minor edits with the close; **pass**; RP-121 done.
- C05 (RP-122): review-round5-C05.json; can close once fixes 1-4 are applied; **revise**, applied (review-round6-C05.json, partial, checked them); RP-122 done.
- C06 (RP-123): review-round6-C06.json; can close now; **pass**; RP-123 done.
- C07 (RP-124): review-round5-C07.json; can close after W1-W6 and W11; **revise**, applied; RP-124 done.
- C08 (RP-125): review-round5-C08.json; can close after wording fixes; **revise**, applied; RP-125 done.
- C09 (RP-126): review-round5-C09.json; can close after the record fixes; **revise**, applied; RP-126 done.
- C10 (RP-127): review-round5-C10.json; can close after fixes 1-5; **revise**, applied; RP-127 done.
- C11 (RP-128): review-round7-C11.json; can close after fixes 1-5; **revise**, applied; RP-128 done.
- C12 (RP-129): review-round6-C12.json; can close after W1-W1d, W2-W2c, W3, W6; **revise**, applied; RP-129 done.
- C13 (RP-130): review-round5-C13.json; can close after fixes 1-8; **revise**, fixes applied; open: RP-130 awaits the red-team reconcile RP-150 (OpenAlex search rerun).
- C14 (RP-131): review-round6-C14.json; no closure field; `node_review` asks to reword the Final wording clause; **revise**, applied; RP-131 done.
- C15 (RP-132): review-round6-C15.json; can close after fixes 1-3; **revise**, applied; RP-132 done.
- C16 (RP-133): review-round8-C16.json; close after one wording fix; **revise**, applied; RP-133 done.
- C17 (RP-134): review-round6-C17.json; `node_review` verdict acceptable as is; **pass**; RP-134 done.
- C18 (RP-135): review-round6-C18.json; can close after fixes 1-7 (node to <= 275 words among them); **revise**, applied; RP-135 done.
- C19 (RP-136): review-round5-C19.json; `node_review` verdict acceptable as is; **pass**; RP-136 done.
- C20 (RP-137): review-round5-C20.json; can close after W1, W2, W4-W6; **revise**, applied; RP-137 done.
