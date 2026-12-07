# Adversarial program-committee review: "MidiGenesis: LLM Plans Compiled by Deterministic Engines, a Transactional Song Workspace, and Seven Preregistered Offline Tests"

Reviewer stance: hostile but fair, computational-systems venue (ISMIR / NIME / ICSE tools track).
Material reviewed: `manuscript.md` (RP-034 draft, 963 lines), `experiments.md`, `preregistration.json`, `deviations.md`,
`baseline.md`, `novelty-matrix.md`, `claim-evidence-matrix.csv`, `counterarguments.md`, `validation-report.md`,
`evidence/literature/C01..C20.json`, `exp/*.py`, and the raw outputs in `out/paper-exp/run1/`. Every number below was recomputed with
`python -I` from the raw JSON or JSONL files, or from the run artefacts (`gen/*.mgproj`, `x5/*.rt.mgproj`,
`gen/*.analyze.json`). Three checks re-ran the pinned Release `midigenesis.exe` offline (`catalog`, `preview`); nothing
else was executed. Line numbers refer to `manuscript.md`.

---

## 0. Summary of the submission

The paper describes a Windows system in which an LLM writes a typed plan (MGL) that seeded C++ engines compile to MIDI,
behind a revisioned workspace with locks and stale-revision refusal. It then reports seven offline experiments
(X1-X7) with no LLM in the loop, two earlier negative studies, and exploratory provider logs. It states plainly what
it does not claim.

The paper is unusually candid. It has a claims-not-made section, a blocked-arms table, a deviations log and a ceiling
result. That candour is its main strength. But the raw data contradict four of the seven headline results as they are
interpreted, and one of the three novelty bullets rests on an experiment that does not test what the bullet says.

## 1. Recommendation

**Weak reject.**

Justification:
1. **No experiment tests the titled contribution.** Every X experiment ran on the offline path (l.22-23, l.412-413,
   l.741-742). The title and abstract lead with "LLM plans". The confirmatory evidence covers the deterministic
   substrate only.
2. **The raw data contradict four headline interpretations:**
   - X2 "ceiling": the prose arm realised the requested genre in only 6 of 24 briefs (M1).
   - X5 "losses were reported": the note-event losses are silent drops of overlapping same-pitch notes (M2).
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

| Location | Manuscript | Raw source | Recomputed | Status |
|---|---|---|---|---|
| Abstract l.24-25; §5.1 l.471-473 | 72/72, Wilson 0.95-1.00; 60/60, 0.94-1.00 | x12_results.json X1 | 72/72 (0.9493-1.00); 60/60 (0.9398-1.00) | match |
| §5.1 l.475 | 24 briefs with 3 distinct outputs | X1.seed_sensitivity | 24/24 | match |
| Table 3 l.488-492 | 24/24 (0.86-1.00); 72/72; Wilcoxon p = 1 | X2.secondary, X2.primary | 0.862-1.00; 72/72; n = 0, p = 1 | match |
| §5.2 l.496 | 77.8 s for a 180 s request | x2_runs.jsonl B01 structured s1 | 77.838 s | match |
| §5.3 l.505-509 | ρ 0.88-0.89; 6/6; Wilson 0.61-1.00; ~3.3, ~6.3, ~9.4 notes/bar | x3_results.json | ρ 0.879-0.893; means 3.33, 6.29, 6.29, 9.35 | match (9.35 rounds to 9.4 only with round-half-up; say 9.35) |
| §5.3 l.511-513 | energy ρ ≥ 0.8 in 1/6 (ρ 0.26-0.89); drums_rock 13.6→14.6; velocity 0/6 | x3_results.json | 1/6 (ambient_pulse 0.894); 0.262-0.894; 13.625→14.625; 0/6 (maximum 0.749) | match |
| Abstract l.30-31; Table 4 | 240/240; 80/80 controls; Wilson 0.95-1.00; 56 exit-4 and 24 exit-5 | x4_results.json | identical; 41 lock setups (6+4+5+4+6+5+4+7) | match |
| Abstract l.32-33; Table 5 | 19/20; 2/24; 21/44 (0.34-0.62); medians 1.0 and 0.954; minima 0.993 and 0.938 | x567_results.json X5.rows | 19/20; 2/24; 0.3375-0.6206; 1.0 / 0.9543; 0.9930 / 0.9380 | match |
| Table 6 | all cells | X6 | all match (for example phrase development: 19/24, -0.105, r -1.00, Holm 1.9e-5) | match |
| Abstract l.36 | accent alignment 11 of 24 within tolerance | X6 invariance_velocity | 11/24 | match |
| §5.7 l.599-605 | median 8 (range 5-10); 0.68 (0.64-0.71); τ 0.42; 62% below 0.5; median \|ρ\| ≤ 0.22; chord-tone vs groove -0.22 | X7 | 8; 5-10; 0.680 (0.645-0.714); 0.422; 0.624; maximum \|median\| 0.2197 | match |
| §4.6 l.458-459 | 1,096 commands (336, 144, 616), all exit 0, about 27 s | attempts*.jsonl | 336 + 144 + 616 = 1,096, all rc 0; 11.1 + 3.3 + 12.4 = 26.8 s | match (but see S2: 360 further `analyze` runs were not logged) |
| §5.8, §5.9 | MG-286/287, MG-375, MG-607, P1a figures | baseline.md §4.2-4.3, experiments.md §4 | consistent | match |

**No arithmetic mismatches were found.** Every count, interval and p-value in the abstract and §5 reproduces from the
raw files.

### 2.2 Mismatches between the manuscript and the data (interpretive, but each is a factual error)

| # | Location | Manuscript says | Data show |
|---|---|---|---|
| N1 | l.495, l.727, deviations.md item 6 | "The offline parser fully reads the template prose" | The prose arm realised the requested preset in **6 of 24** briefs. In the other 18 the project metadata says `preset: progressive_trance`; for example B01 "Jig ..." gives progressive_trance with `drums_four_on_floor`. The structured arm got 24 of 24. |
| N2 | l.588-589, l.743, l.401-403 | X4-X7 material spans "24 genre presets" | 19 of the 24 prose-arm seed-1 projects are progressive_trance (18 fallbacks plus B12). The composite profile in 190 of 240 X7 analyses is `progressive_trance`. |
| N3 | Abstract l.32-33; l.552-556; conclusion l.819 | "The losses were reported by the decompiler", "not silent" | The lost note events are overlapping same-pitch notes, dropped with no diagnostic. 02_long_watch loses 16 PAD notes; all 16 overlap a longer note of the same pitch. Across five generated projects, 871 of 875 lost events (B01 299/302, B02 114/114, B08 58/58, B12 156/156, B23 244/245) are of this kind. No events were added. The decompiler notes cover metadata, chord-symbol splits and renames, not these drops. |
| N4 | l.552-553 | The 02_long_watch exception is caused by 4 recorded engine tracks kept as explicit notes | 01_ignition gets the same "5 recorded engine(s) are not re-run; their notes are kept exactly" note and is identical, so this does not explain the difference. The cause is N3. |
| N5 | l.554-555 | Chord splits are a reported kind of loss | B21 reports 3 chord splits and is identical. Chord splits act on chord symbols, not note events. |
| N6 | Abstract l.37-38; l.602-603, l.607-608; l.822-823 | "the composite ranking depended strongly on its weights (median τ 0.42)" | `x567_run.py` l.201-205 correlates the **fixed** composite (a genre weight profile over the analyzer's metrics, `src/cli/main.cpp` l.194-197) with random weightings of **five different** objectives. The composite's weights were never varied. For reference: two random weightings of the same five objectives agree at median τ 0.56, and the composite against equal weights gives τ 0.47. |
| N7 | Abstract l.37; l.600-601, l.607-608 | "0.68 of non-dominated candidates fell outside the composite top three", read as the scalar discarding trade-offs | Under **any** ranking that is random with respect to dominance, the expected fraction outside the top 3 is 3/10 subtracted from 1, that is **0.70**, whatever the ND count. A permutation null over the observed ND counts has mean 0.700 (95% 0.663-0.737); P(null ≤ 0.680) = 0.14. The mechanical floor (the top 3 all ND) is 0.59. The composite is therefore indistinguishable from a random ranking on this endpoint. |
| N8 | Abstract l.28; l.506-509; l.820-821 ("three-step switch") | `density` behaves as a 3-level step function | `catalog contour_arch` gives `param=density min=1 max=4 default=2`. Levels 0.2-0.8 map to 1.6, 2.2, 2.8 and 3.4. Preview hashes show 1 = 1.6, 2 = 2.2 = 2.8 = 2.99, 3 = 3.4, and 4 is distinct. The parameter has 4 integer levels, the mapping never sampled 4, and the "step" is silent truncation, which §3.3 l.271-272 itself reports from the lab sweep. `energy` is likewise identical at 0.2, 0.4 and 0.5 for drums_rock. |

---

## 3. Statistics code and preregistration conformance (task 2)

### 3.1 `exp/stats.py`

| Function | Verdict | Notes |
|---|---|---|
| `wilson` | correct | Standard score interval with z = 1.95996, clamped to [0, 1]. The self-test value 0/10 gives 0.2775. |
| `wilcoxon_signed_rank` | correct | Exact enumeration of the W+ distribution over doubled midranks, so it is exact conditional on ties. Two-sided p = 2·min(tail), capped at 1. Zeros are dropped (Wilcoxon's convention, as preregistered). Rank-biserial r = (W+ − W−)/(W+ + W−) is correct. **Caveat:** with zeros dropped, r = −1.00 for phrase development hides 5 of 24 unchanged pieces (S13). The code is exact for every n, not only n ≤ 25 as §4.4 l.419 says; this is harmless. |
| `mcnemar_exact` | correct | Two-sided exact binomial on the discordant pairs. |
| `holm` | correct | Step-down with enforced monotonicity; the self-test passes. |
| `spearman` | correct | Pearson on midranks; NaN on constant input. |
| `kendall_tau_b` | correct | The pairs counted as tied-in-x-only and tied-in-y-only appear in symmetric factors, so the product equals the tau-b denominator. Joint ties are excluded. |
| `bootstrap_ci` | correct | Percentile bootstrap, 10,000 resamples, seed 20261203, indices 250 and 9749. It is a cluster bootstrap only because callers pass one value per brief, which X7 does. |
| `median` | correct | |
| **Missing** | **Newcombe interval** | The preregistration (`effect_sizes`) and §4.4 l.422 promise Newcombe intervals for differences of proportions. No function exists and no such interval is reported. This is an undisclosed omission (S2). |

`x3_run.py` `midi_notes`: the SMF parser handles running status, meta and sysex correctly for this use. It counts
note-ons with velocity > 0 on every channel.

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
  - The engine-project losses are silent (N3).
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

Method: every author-year citation in §1-§10 was mapped to its reason and checked against that reason's counted links
(`counted == True`) and revised wording in `evidence/literature/C*.json`. "But see" citations were checked against
`counterarguments.md`.

**All 47 cited groups use counted links of a matching reason, or a listed contrary work.** No citation cites a work
that is uncounted for its reason. The problems below concern support that is weaker than the sentence, or misplaced
citations.

| # | Location | Sentence (abridged) | Reason / counted links | Problem | Fix |
|---|---|---|---|---|---|
| C1 | l.301-303 | "Standardized scenarios, prompts and evaluation code remove implementation differences ..." (Liang 2023; Biderman 2024) | C11-R1 | About **evaluation** standardisation, placed in the provider-layer design paragraph as if it justified a provider factory. Non sequitur. | Move to §6 RQ11 (it is already used correctly at l.699) or delete here |
| C2 | l.479-480 | LLM outputs "are not deterministic even at 'deterministic' settings" (Atil 2024; Ouyang 2025) | C01-R3: "vary across runs in practice (hosted APIs ...)"; both links indirect, Atil a preprint | The sentence generalises to all LLM outputs, local greedy decoding included | "hosted LLM APIs have been measured to vary across runs even at temperature 0" |
| C3 | l.259-261 | Hierarchical or cascaded generation "is associated with better whole-song structure than flat generation" (Wang 2024; Zou 2022) | C02-R1 (both indirect) | The revised reason carries a caveat the sentence drops: the structure-graph-conditioned PopMNet was rated *below* an unconditioned baseline. That evidence is in Zou 2022 (MELONS), one of the two cited works (counterarguments.md, C02 "Missed by worker"). | Add the caveat |
| C4 | l.262-263 | A generator given an explicit boundary timeline "marks phrase boundaries more often than its ablations" (Dai 2020; Naruse 2022; Dai 2022) | C02-R3 | Only Naruse 2022 is a generator with explicit positions and ablations; the two Dai works are corpus analyses. The same Naruse work shows that repeated phrase labels did not produce similar phrases (counterarguments C02-R2). | Attribute the generator clause to Naruse alone and add the qualification |
| C5 | l.254-255 | "the one comparison with direct LLM note writing is a preprint on 21 prompts (Lu et al. 2023; von Rütte et al. 2023)" | C01-R1 | FIGARO (von Rütte) makes no LLM comparison; the shared parenthesis implies it does | Split: "(Lu et al. 2023); see also von Rütte et al. 2023 for attribute control" |
| C6 | l.589-590 | The X6 vs MG-287 disagreement "is consistent with metric distributions differing markedly across genres and corpora" (Yang and Lerch 2020; Dong 2020) | C13-R2 | The reason concerns distributions of metric values, not known-groups pass or fail. The X6 material is mostly one genre (N2), so the explanation is unsupported. experiments.md l.102-103 goes further: "This supports C13-R2". That uses the paper's own data as support for a literature reason, which is circular. | Remove, or say "the cause is unknown; material, n and generator differ" |
| C7 | l.613 | "but see Allmendinger et al. (2022): with many objectives, dominance stops discriminating" | Contrary to C14-R2 | Used as "but see" for a statement it actually **supports**; 5 objectives is not "many" in that work (about 50% Pareto-optimal at m = 7) | "consistent with Allmendinger et al. (2022), where ..." |
| C8 | l.719-721 | Circularity bullet: "Chord context defines measurable pitch relations (Yeh 2021; Choi 2021), but measures such as chord-tone ratio ... can rise because a plan hard-codes them" | C15-R1 | The citations support only the first clause. Their placement makes the circularity argument look literature-backed. | Put the citation after the first clause |
| C9 | l.183-184 | "but see Hadjeres et al. (2017) on the effort such rule bases take and their limited stylistic fidelity" | C03-R1 contrary | DeepBach reports this second-hand about Ebcioğlu's system. Weak contrary evidence. | "Hadjeres et al. (2017) report that an earlier rule-based system (Ebcioğlu) ..." |
| C10 | l.137-138 | Role prompts partition a task ... (Deng 2024; Qian 2024; Dong 2024) | C04-R1 (all indirect, not budget-matched) | Matches the wording, but Deng 2024 (ComposerX) is the same system whose single-agent comparison in CoComposer is contrary (l.134-136). The tension is acknowledged; fine. | None needed; optionally note it |
| C11 | l.641-642 | Proxy over-optimisation (Gao 2023; Jaques 2017) applied to MG-287 gaming | C13-R3 | The reason caveats that this concerns *strong* optimisation pressure and is not inevitable when selecting from finite pools. MG-287 used 40 random single-metric mutations. | Add "strong" or narrow the inference |
| C12 | l.134-136 vs counterarguments.md l.43 | CoComposer: single GPT-4o "at or above ComposerX on all four axes" | novelty-matrix l.112 agrees with the manuscript; counterarguments.md says "on all four ... axes **except PC**" | The paper's own sources are inconsistent | Re-check CoComposer Table 2 and fix one of the files |

Spot-checked and correct: l.59-61 (C01-R1, C01-R2, C07-R1), l.139-140 (C04-R3), l.142-143 (C04-R4, honestly
"no supporting study"), l.255-258 (C01-R2 plus Tam "but see"), l.261-262 (C02-R2), l.272-275 (C03-R1, C03-R2),
l.291-300 (C10-R1..R3, C12-R1, C12-R3), l.324-334 (C07-R1..R4, C09-R1, C09-R2), l.343 and l.715 (C13-R1),
l.515-517 (C16-R3), l.556-559 (C08-R4, caveat kept), l.609-611 (C14-R1, C14-R2), l.618-619 (C20-R3), l.680-683
(C05-R1, C05-R4), l.697 (C04-R1 "not budget-matched"), l.739-740 and l.828-831 (C20-R1, C20-R4), l.809-810 (C19-R2).

**Wider point (S10):** 126 of 201 counted links are indirect (validation-report.md l.9). §3.4 and §3.6 cite about 25
database, RPC and privacy works for mechanisms the paper itself calls "design rationale, not an evaluated result"
(l.300). A PC will read this as padding. Keep at most one citation per mechanism.

---

## 6. Honesty audit (task 5)

| Item | Verdict |
|---|---|
| Listening, quality and creativity inferences | **None found.** Repeated disclaimers (l.42, l.466-467, l.592, l.612, §9). |
| Exploratory vs confirmatory labelling | Good for §5.9 and `energy`. Weaker for P1a: it is used in the X2 discussion (l.499-501) as "the opposite failure", which mixes evidence classes. It is labelled, but it ran on a post-pin build (EP-25, fix 08892d1e); state the build. baseline.md §4.1 still says the P1a Claude arm was "not run", which is stale. |
| Blocked arms | Clearly tabulated (Table 7). Good. |
| Claims-not-made (§9) | Good, but contradicted by the conclusion. l.816-819 says "this separation gave byte-identical reproduction (X1), refused every injected ... edit (X4), and roundtripped system-written plans almost without loss (X5)". That is a causal attribution to the plan/engine separation with no ablation. X4 has nothing to do with that separation, and X5's "almost without loss" hides silent drops. |
| Abstract vs body | The abstract carries four statements the data do not support: l.26-27 (ceiling), l.28 (three-step), l.32-33 (losses reported), l.37-38 (weights). It also states 110 metrics without the unpinned or 39-reachable caveat (l.17). |
| Title | Leads with "LLM Plans Compiled by Deterministic Engines". No experiment has an LLM. Misleading framing for a confirmatory paper. |
| "Preregistered" | Internal, git-timestamped 11 minutes before the runs; the X4 harness was committed after the X4 run (D6, D10). Say so. |
| Deviations log | Honest about what it lists (the ceiling, gap fill, X4 codes). Misses D1-D3, D7 and D8. |
| Placeholders | Authors, URL and AI-assistance statement are placeholders (l.7-9, l.857). The AI-assistance statement must be written: the fixtures, the analysis and much of the text were produced by an AI research session (l.409-410). |
| Cross-reference | l.796 "(CoComposer, Table 2)" reads as this paper's Table 2 (the status summary). Write "CoComposer's Table 2". |

---

## 7. Required changes

### Must-fix

**M1. X2 and material: report the genre failure; correct "fully reads" and "24 genre presets".**
Locations: abstract l.26-27; l.401-403; l.494-497; l.588-589; l.727-728; l.743; deviations.md item 6.
- Add an exploratory, post hoc genre-adherence row: prose 6/24, structured 24/24, exact McNemar p ≈ 7.6e-6. Label it
  clearly as not preregistered.
- Replace "the parser fully reads the template prose" with "the offline parser read tempo, key, metre and duration
  but mapped 18 of 24 genre names to the default preset".
- State that the X4-X7 material is 19 of 24 progressive_trance. Remove the genre-diversity explanation at l.588-590.
- Recast X2 as "on the four scored attributes the arms were tied; on genre (unscored) they differed".

**M2. X5: the losses are silent.**
Locations: abstract l.32-33; l.552-559; l.819; experiments.md l.64-74.
- Report that 16 of 16 (02_long_watch) and 871 of 875 (five generated projects) lost events are overlapping
  same-pitch notes, dropped without any decompiler diagnostic.
- Delete the engine-track explanation for 02_long_watch.
- Store full decompiler stderr, not 300-character tails, and categorise the messages as preregistered (D2).
- Run the missing MIDI export → re-import and tempo/metre map comparisons (D1), or disclose them as not run.

**M3. X7: fix both interpretations.**
Locations: abstract l.37-38; l.599-613; l.822-823; experiments.md l.106-118.
- Report the random-ranking expectation (0.70) and the permutation null (0.663-0.737; P(null ≤ 0.68) = 0.14) beside
  0.68, plus the floor (0.59). Conclude that the composite is not distinguishable from a random ranking at retaining
  ND candidates.
- Replace "depended strongly on its weights" with "agreed only moderately with weighted sums of five other
  objectives (median τ 0.42; two random weightings of those five agree at median τ 0.56)".
- Disclose that 190 of 240 composites used the `progressive_trance` weight profile, because the project metadata
  preset was the fallback.

**M4. X3: the step function is truncation.**
Locations: abstract l.28-29; l.505-509; l.820-821; experiments.md l.52-56.
- State that `density` is an integer in [1, 4], silently truncated. The mapping 0.2-0.8 sampled 1, 2, 2 and 3 and
  never sampled 4.
- Either re-run at the integer levels 1-4 as a labelled exploratory follow-up, or report "monotone over the three
  sampled integer levels; continuous control untested".
- Do the same check for `energy`, which is identical at 0.2, 0.4 and 0.5.
- Replace the ρ ≥ 0.8 reading with an effect size: response range relative to between-seed SD.

**M5. X4 and the novelty bullet 2: narrow the claim or add the adversarial cases.**
Locations: abstract l.30-31; l.82-83; l.520-540; l.818; Table 1 row 1.
- Either add these cases:
  - a stale-but-non-conflicting edit;
  - a commit that clears `locked` and edits in one request;
  - a `lock_change` from a non-person actor;
  - unlocked-track edits while another track is locked (false-refusal controls);
  - a randomised class order.
- Or rewrite the claim as "the CLI refused whole-score replacements with a non-head base token, edits to tracks
  flagged locked in the submitted score, and schema-invalid scores".
- Remove "AI-proposed" from the X4-based claims: no AI actor or actor distinction was exercised.
- Report 56/80 as schema or range refusals, and add a clustered (per-workspace) interval (D4, D5).

**M6. Title, framing and Table 1 must match what was tested.**
Locations: title l.1; abstract l.15-21; l.80-81; Table 1 column 3.
- Retitle, for example "A deterministic, transactional substrate for LLM-planned symbolic composition: system and
  seven offline tests".
- Split novelty bullet 1 into "design (untested with LLM authorship)" and "tested: seeded replay of the offline path".
- Rename the Table 1 column to "LLM output expanded by seeded generative engines". ABC → MIDI is also a deterministic
  compile.

**M7. Close the novelty gaps before submission.**
Locations: l.79-87; l.99-101; l.155-156; l.180-181; §10 future work item 7.
- Read SeraEdit in full, and M6(GPT)3 and MusicAgent in full.
- Search the "LLM writes music-DSL or live-coding code, rendered by a deterministic interpreter" category.
- The paper itself says M6(GPT)3 "must be checked before submission" (l.181). It cannot go out with that sentence.

**M8. Remove the causal attribution in the conclusion.**
Location: l.816-819.
- Replace "this separation gave ..." with "on the offline path, X1 found ..., X4 found ..., X5 found ...". No ablation
  tested the separation.

### Should-fix

- **S1.** §4.1 l.382-385: say the preregistration is internal, committed at 8e671c2c (04:36 UTC) 11 minutes before
  the first run, with no external registry. State that `x4_run.py` was committed after the X4 run and that the X4
  fault list and order were not in the preregistration (D6, D10).
- **S2.** §4.5 and deviations.md: add D1 (X5 MIDI re-import and tempo/metre maps not run), D2 (decompiler messages
  truncated), D3 (Newcombe intervals not computed), D4 (X4 Wilson over cases, not units) and D7. For D7, log both
  `analyze` runs, or use the logged run's full stdout, check its return code, and correct l.459 "Each command is
  logged".
- **S3.** §5.6 and abstract l.34-36: call accent alignment a preregistration misassignment like interval entropy
  (D8), and report "5 of 5 testable pitch metrics passed; 2 misassigned; 1 unmeasurable". Add a null-perturbation
  control (re-serialise with no change) and at least one graded, musically plausible degradation, because a full
  pitch shuffle is a low bar.
- **S4.** §5.7 l.604-605: give bootstrap intervals for the median objective correlations. With 10 candidates per
  brief, −0.22 is not distinguishable from zero; drop "mild conflict" or qualify it.
- **S5.** §5.3: report response magnitudes. drums_ambient_pulse "passes" with +0.125 notes per bar (2%).
- **S6.** §5.1: add at least one environment perturbation (other working directory, environment and thread count),
  or say explicitly that none was tried. Note that the 20 MGL fixtures were authored by the research session.
- **S7.** Citation fixes C1-C9 and C11 (§5 of this review).
- **S8.** Abstract l.17: "110 metrics (count from an unpinned binary; 39 reachable through the pinned CLI)".
- **S9.** l.796: "CoComposer's Table 2". Reconcile counterarguments.md l.43 ("except PC") with l.134-136 and
  novelty-matrix l.112 (C12).
- **S10.** Cut the citation padding in §3.4 and §3.6 to one citation per mechanism. The provider layer is untested
  rationale (l.300) and needs a sentence, not 15 references.
- **S11.** §5.9: state which build each exploratory run used. P1a Claude ran after EP-25, a post-pin change. Update
  baseline.md §4.1 ("Claude arm not run").
- **S12.** §7.2: name the preregistration design flaw in X2. The brief metre equals the preset metre by construction
  (`briefs.py` l.36), and tempo and key reach the structured arm as flags, so only genre and duration could have
  separated the arms, and genre was not scored.
- **S13.** Table 6: report zero differences next to r. Phrase development's r = −1.00 hides 5 of 24 unchanged pieces.
- **S14.** Add basic systems numbers expected at a tools venue: per-command wall time distribution (it is already in
  the logs: 26.8 s for 1,096 commands, 132 s for X4), project sizes and build time.

---

## 8. Reproduction notes for the authors

All checks used only local files and the pinned binary offline:
- **Genre:** `load_project('out/paper-exp/run1/gen/Bxx_prose_s1.mgproj')['metadata']['preset']` against
  `briefs.json` `preset` gives 6/24 for the prose arm and 24/24 for the structured arm.
- **Silent loss:** take `Counter(canonical_events(orig)) - Counter(canonical_events(rt))` for
  `mgl/02_long_watch_s1_a.mgproj` against `x5/02_long_watch_s1_a.rt.mgproj`. That gives 16 PAD events, each
  overlapping a longer same-pitch note (for example ids 1910/1912 at ticks 38400/39360, pitch 55).
- **X7 null:** with a uniform random top 3 among 10 candidates, the expected ND fraction outside the top 3 is 0.70.
  Simulation over the observed ND counts (20,000 draws, seed 1) gives mean 0.700, 95% 0.663-0.737, and
  P(≤ 0.680) = 0.142.
- **X7 τ baselines:** from `gen/*_prose_s{1..10}.mgproj.analyze.json`, composite vs equal-weight sum: median τ 0.467.
  Random weighting vs random weighting of the five objectives: median τ 0.556.
- **X3 truncation:** run `midigenesis preview contour_arch --param density=v --seed 1 --bars 8` for
  v ∈ {1, 1.6, 2, 2.2, 2.8, 2.99, 3, 3.4, 4}. The MIDI sha256 groups are {1, 1.6}, {2, 2.2, 2.8, 2.99}, {3, 3.4} and
  {4}. For `drums_rock` energy, 0.2, 0.4 and 0.5 are identical.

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
