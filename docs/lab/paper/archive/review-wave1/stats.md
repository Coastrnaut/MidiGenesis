# RP-179 referee report: evaluation statistics and reproducibility (field `stats`)

## Reviewer and venue lens

Methods and statistics referee with a reproducibility focus (TISMIR methods reviewer / TMLR reproducibility reviewer). Simulated referee (RP-179 task T009); the report reads the manuscript at the pinned build f30c9b8d as a methods and reproducibility reviewer would: construct validity of symbolic metrics, circularity, deterministic tests presented as experiments, sample sizes and multiplicity, preregistration versus deviations, multi-objective selection evidence, and what "reproducible" means for one machine.

## Claims covered

C02, C06, C13, C14, C16, C20; manuscript sections 4 (Method) and 5 (Results); `preregistration.json`, `protocol.md`, `deviations.md`.

## Summary

The manuscript is unusually candid: it relabels its own preregistered experiments as ceiling-bound, reports 22 deviations, separates post hoc analyses, reports deterministic checks as counts rather than rates, and confines its thesis to byte-identical realisation of recorded plans on one machine. Most of the objections a methods referee would normally raise (deterministic tests dressed as experiments, Wilson intervals over sequential cases, X7 endpoint without a null, internal preregistration) are already answered. What remains: (1) the X7 non-dominated count equals the exact expectation for five independent random objectives (8.13 of 10), and the planned rerun (pools of 32, five objectives) would again saturate (about 20 of 32 expected under independence), so it cannot test C14 as designed; (2) C13's concession that distribution metrics 'commonly' rank systems as listeners do rests on rank comparisons over 4, 7 and 12 systems that cannot establish agreement or disagreement, and the symbolic evidence is one 4-model, 5-listener study; (3) the abstract foregrounds an ITT key comparison (Qwen pipelines 23 and 13 of 30 vs the parser's 20) on the 30 prompts of the tuning set, with one sample per cell, while a sealed holdout set exists; (4) X6's known-groups and invariance tests show sensitivity to a full pitch shuffle under a uniform absolute tolerance, which C13-R1 words as 'checked' constructs; (5) the X1-X7 run outputs are not deposited (only hashes, outside version control) and the release is on hold, so 're-executable and inspectable' (C20) is not yet true for an outside reader. Several smaller items concern terminology (reproducible vs repeatable), an unrecorded protocol departure (no sample-size or sensitivity analysis, which protocol.md required), pseudo-replication across 19 same-preset pieces, unreported cross-compiler hash-test agreement, and in-domain repair-turn data that C06 ignores.

## Strengths

- Deterministic outcomes (X1, X4, X8 measures 1-4) are reported as counts over enumerated cases, not as sampled rates with intervals (sec 4.4, App. F.1); the earlier Wilson intervals over sequential X4 cases were withdrawn (deviation 15).
- Ceilings and floors are named in the results themselves ('Reading the confirmatory set', sec 5) and in Table 8 with a planned rerun per experiment.
- The X7 endpoint is reported against a post hoc random-ranking null (0.70, permutation 95% 0.66-0.74) and the composite's tau against random-weight agreement, so the null result is not oversold (App. G.7, deviation 16).
- The deviations file is append-only, timestamped, and discloses uncomfortable items (X4 harness committed after the run, 360 unlogged analyze runs, X8 analysis script after the run, compiler version not recorded).
- X8 reports both intention-to-treat and per-protocol adherence and states that ITT losses come from failed acceptance; repair-turn counts (48/77/58) are disclosed together with the product's one-turn limit.
- C20 already separates repetition on one machine from replication and robustness, and C14 already concedes that X7 shows neither a loss nor a gain.

## Major objections

### stats-01 (C14; method)

For n candidates on d independent continuous objectives the expected number of non-dominated points is sum_{k=1..n} (-1)^(k+1) C(n,k) / k^(d-1). For n = 10 and d = 5 this is 8.13 (our simulation, 20,000 draws: median 8, 95% range 5-10). X7 observed a median of 8 of 10 non-dominated (range 5-10), exactly the independence expectation. X7 therefore cannot distinguish its five objectives from noise with respect to dominance, which is stronger than 'did not meet the condition'. The planned rerun in Table 8 ('four rankers on 48 pools of 32 candidates') keeps five objectives; the same expectation for n = 32 is 20.2 of 32, so most candidates will again be non-dominated and any ranker's top-k will again sit near a random-ranking null. The rerun as designed cannot test C14's condition ('objectives genuinely conflict, are few, and the pool populates the front').

- Basis: reasoning
- Prior status: answer_insufficient (manuscript App. G.7 and sec 5.7 (cite Allmendinger et al. 2022 qualitatively; no numeric null for the non-dominated count); sec 5.9 Table 8 (X7 rerun design); lit/C14.json revised_claim)
- Proposed answer: narrow. Add to sec 5.7/G.7: 'With five independent continuous objectives, 8.1 of 10 candidates are non-dominated in expectation (95% range 5-10); the observed median 8 matches this, so dominance in X7 carries no information beyond independent noise.' Redesign the Table 8 X7 rerun: choose two or three objectives with a measured negative correlation on pilot pools (report it with an interval), report the independence expectation of the non-dominated count beside the observed count, and size pools so that the expected front is a small fraction of the pool.

### stats-02 (C13; overclaim)

The concession clause 'Distribution-level metrics commonly rank systems in the direction of listener panels' rests on rank comparisons over very few systems: Lehmkuhl et al. 2025 compared 4 models with 5 listeners (FMD order decided by 176.40 vs 176.80, reversed by the appendix value 176.38); Huang et al. 2025 compared 7 audio systems (FAD tau 0.14, p = 0.77; MAD tau 0.62, p = 0.07); Grotschla et al. 2025 compared 12 audio systems. With 4 systems a perfect Kendall agreement has a one-sided permutation probability of 1/24 = 0.042 and one swap is not distinguishable from chance; with 7 systems neither 'agreement' nor 'disagreement' is established. 'Commonly' is therefore not supported in either direction, and the only symbolic evidence is the 4-model study. A 2025 survey states that symbolic evaluation lags audio evaluation and relies on feature measures that lack validation against perception (arxiv:2509.00051). Per-construct agreement can be shown (Aria-Structure: a symbolic return metric with a random-theme control tracked three raters at Spearman 0.84 over 7 methods) but the same paper shows the construct is not quality.

- Basis: arxiv:2509.00051, arxiv:2612.00553, reasoning
- Prior status: answer_insufficient (lit/C13.json argument_note and redteam_response (Round-4 widening of the concession to Lehmkuhl, Grotschla and Huang MAD); manuscript sec 7 'Construct validity')
- Proposed answer: narrow. Replace 'commonly rank systems in the direction of listener panels' with 'have ranked systems roughly in the listeners' order in the few comparisons made (4 symbolic piano models with 5 listeners; 7 and 12 audio systems), too few systems to establish agreement or disagreement'. Keep the system-level vs per-piece distinction.

### stats-03 (Abstract; sec 5.8 (X8 measure 5); method)

The abstract reports that 'counting failed cells the Qwen pipelines met the key in 23 and 13 of 30 prompts, against the parser's 20'. This is a between-arm comparison on the 30 prompts of the tuning set (docs/lab/engineering/protocol/prompts/tuning.json), with one recorded answer per cell, LLM acceptance after up to two repair turns (one more than the product allows), and a parser whose misses are a deterministic function of two phrasings (hyphenated accidentals and bare tonics) whose frequency in this prompt set decides the sign of the contrast. The body correctly calls the contrast 'a deterministic property of the rule parser's coverage, not a sampled effect', but the abstract presents numbers that read as an adherence comparison, and 'development prompts' hides that a sealed holdout exists and was not used. The prompt set's phrasing frequency is not a population quantity.

- Basis: reasoning
- Prior status: answer_insufficient (manuscript sec 5.8 'Stated attributes' and 'Scope of X8'; sec 7 External validity ('30 development prompts'); App. F.4 (sealed holdout not reused))
- Proposed answer: narrow. Abstract: 'The 176 scored plans copied the stated key and hinted tempo into their metadata; the product's rule parser missed the stated key in 10 of 30 tuning prompts, all with a hyphenated accidental or a bare tonic.' Drop the 23/13 vs 20 comparison from the abstract; in sec 5.8 name the prompt set as the tuning set and, if feasible at no cost, report parser key coverage on unseen paraphrases.

### stats-04 (C13-R1; sec 5.6 (X6); construct validity)

C13-R1 says 'whether a given metric captures its construct must be checked per metric (X6 checked five)'. X6 shows that five pitch metrics fall under a full within-track pitch shuffle and stay within an absolute 0.05 under tempo, velocity and transposition changes. A full shuffle destroys every pitch-order property at once, so falling under it is a sensitivity (known-groups) check, not convergent or discriminant validity: there is no control metric that should not move, no graded manipulation, no identity re-serialisation, and the material comes from the system's own engines (chord-tone ratio falls because the engines place chord tones on beats). The invariance criterion uses one absolute tolerance for metrics whose scales and between-piece spreads differ, which is not an equivalence test against a smallest effect of interest (Lakens 2017). 'Checked' overstates what X6 licenses.

- Basis: doi:10.1177/1948550617697177, arxiv:2612.00553, reasoning
- Prior status: answer_insufficient (manuscript App. G.6 'A low bar, and a confound'; sec 7 Construct validity; Table 8 X6 rerun (graded levels, untouched baseline, constant and random control metrics) answers the design but not the claim wording)
- Proposed answer: narrow. C13-R1: '(X6 found that five pitch metrics fall under a full within-track pitch shuffle and stay within a fixed tolerance under tempo, velocity and transposition changes: a sensitivity check on the system's own output, not a validation of their constructs)'. For the rerun, set per-metric equivalence bounds from the between-piece SD and test them with TOST.

### stats-05 (C20; Reproducibility statement; method)

C20 says the deterministic path is 're-executable and inspectable', and the reproducibility statement says run outputs are 'stored outside version control' and identified only by hashes in artifact-manifest.json; the release tag is on hold and no archival identifier is given. The X1-X7 outputs (out/paper-exp/run1, posthoc) are gitignored, so an outside reader can neither inspect them nor check the hashes without rebuilding on Windows with MSVC and Qt 6.11.1, and the build compiler was recovered only post hoc (deviation 18). The evidence offered for C20 is therefore about the authors' own ability to re-execute, not an outsider's. The X8 inputs are tracked in the repository, which is good, but its raw outputs (out/paper-exp/x8) are not.

- Basis: doi:10.3389/fninf.2017.00076, reasoning
- Prior status: new
- Proposed answer: concede. Either deposit the pinned source, the two executables, the briefs, all run outputs and post hoc outputs with a persistent identifier before submission, or narrow C20 and the statement to: 'the authors re-executed the deterministic path; outputs are identified by hash and available on request; an outside re-execution needs a Windows MSVC and Qt 6 build'.

## Minor objections

### stats-06 (sec 4.1; protocol.md; method)

protocol.md requires 'pilot variance informs prospective sample size', but preregistration.json fixes 24 briefs, 6 strategies (X3) and pools of 10 (X7) without any sample-size or sensitivity analysis, and no deviation records the departure. With all X2 differences tied the question is moot for X2, but X3 (6 strategies, Wilson 0.61-1.00) and X7 (10 candidates, SE about 0.33 per correlation) are underpowered by construction. The planned reruns in Table 8 are the place to fix this.

- Basis: reasoning
- Prior status: new
- Proposed answer: concede. Add a deviation: 'No sample-size or sensitivity analysis was made, contrary to protocol.md.' For each Table 8 rerun, state the minimum detectable effect at the planned n, and register the reruns with a third party (for example OSF) before running.

### stats-07 (sec 5.6 and 5.7 (X6, X7 inference); method)

X6 reports Holm p < 0.001 and X7 reports cluster-bootstrap intervals over 24 briefs, but 19 of the 24 pieces share the progressive_trance preset (and 190 of 240 composites its weight profile), all generated by the system's own engines. The effective number of independent material types is closer to 6 than 24, and p values and intervals computed as if briefs were exchangeable samples overstate the precision of any statement beyond this material.

- Basis: reasoning
- Prior status: already_answered (manuscript sec 7 External validity ('19 of 24 pieces on one preset'); App. I.1.3 Material)
- Proposed answer: narrow. Add to the X6 and X7 paragraphs: 'p values and intervals describe these 24 pieces, 19 from one preset; they do not estimate behaviour on other material.' Optionally report a preset-clustered bootstrap.

### stats-08 (C20-R1; Abstract and Thesis; framing)

The abstract and thesis say the substrate 'makes the realisation of recorded LLM plans reproducible'. What was measured is a same-team, same-machine, same-build rerun seconds later, which ACM's terminology calls repeatability and Goodman et al. call methods reproducibility; reproducibility in the ACM sense needs a different team and setup (Plesser 2018). C20 already distinguishes repetition from replication, but the headline word does not follow it.

- Basis: doi:10.3389/fninf.2017.00076
- Prior status: new
- Proposed answer: narrow. Define the terms once (sec 4.4 or 5.1, citing Plesser 2018) and write 'repeatable on one machine and build (ACM repeatability)' in the abstract and thesis.

### stats-09 (C20-R1; deviation 18; missing comparison)

Deviation 18 notes that CI (Visual Studio 2022) and local builds (Visual Studio 2026) pass the same pinned-hash tests, and then declines to report this as a result. That agreement is cheap, existing evidence for the cross-compiler experiment C20 proposes. Running the X1 census (or the X8 hash census) once on the CI toolchain would turn the proposal into a two-compiler result at no provider cost.

- Basis: reasoning
- Prior status: new
- Proposed answer: defend. Report the pinned-hash tests (names, number of hashed outputs) that pass on both toolchains as a small cross-compiler observation, or run the X8 census on the CI build and report byte identity per plan.

### stats-10 (C06-R3; missing comparison)

C06 says the loop is untested in-domain. For constraint satisfaction (not quality) the paper holds in-domain observational data: of 229 recorded cells, 48 plans were accepted without repair, 77 after one validator-guided repair turn and 58 after two, and 46 cells (2 Claude, 44 Qwen) failed (sec 5.8). This is an uncontrolled observation of a bounded loop with a sound, uneditable check raising acceptance, strongly dependent on the model, which is exactly C06's shape. It lacks the resampling-against-the-same-check baseline C06 itself demands.

- Basis: reasoning
- Prior status: new
- Proposed answer: defend. Add to C06-R3: 'In MidiGenesis's recorded benchmark, acceptance by the compiler rose from 48 to 183 of 229 cells over up to two validator-guided repair turns, mostly for Claude; with no resampling baseline this is observation, not evidence that feedback beats resampling.'

### stats-11 (C02-R1; method)

C02-R1's rated evidence treats stimuli as fixed: Wang et al. 2024 rated 3 selected samples per model (57 participants), MELONS used 12 professionals, PopMNet reports no test. Inference from a few selected stimuli generalises to those stimuli, not to the model. Protocol reporting in the field is weak: of 150 ISMIR music-generation papers (2020-2025), only 5 linked their questionnaires (Silveira et al. 2026). The claim already says 'few, unreplicated studies'; it should add that the ratings rest on few selected stimuli per model.

- Basis: arxiv:2611.21809, reasoning
- Prior status: already_answered (assertionoutline.md C02 revised claim ('few, unreplicated studies ... not perceptually validated'); C02-R1 node)
- Proposed answer: narrow. C02-R1: '... and with better rated whole-song structure in two listening studies, each on a few selected samples per model (3 in Wang et al. 2024) ...'

### stats-12 (C16; overclaim)

C16 states that explicit parameters make attributes 'settable and measurable' and that for a deterministic engine this holds by construction. X3 found that density's fractional levels are silently truncated to integers (level 4 never sampled) and that energy gives byte-identical output for every value from 0 to 0.5. 'By construction' is true only at the engine's actual (integer or thresholded) levels; the claim text does not say so, although the red-team response does.

- Basis: reasoning
- Prior status: answer_insufficient (lit/C16.json redteam_response (X3 truncation conceded there); manuscript sec 5.3)
- Proposed answer: narrow. C16: 'for a deterministic engine this holds by construction at the levels the engine actually distinguishes (X3: density at four integer levels, silently truncating fractions; energy identical from 0 to 0.5)'.

## Questions to the authors

1. X8 uses the 30 prompts of docs/lab/engineering/protocol/prompts/tuning.json. Were the product's system prompts, MGL grammar hints or repair messages developed on these prompts? If so, please say 'tuning set' rather than 'development prompts' and state the consequence for the adherence counts.
2. The parser proxies (P-text, P-hint) need no provider call. Would the authors run them on the sealed holdout prompts (or on a fresh set of paraphrases) to estimate the parser's key coverage on unseen phrasing, without opening the LLM side of the holdout?
3. What is the expected number of non-dominated candidates among 10 (and 32) candidates on five independent continuous objectives, and how does the observed median 8 of 10 compare with it? (Our computation: 8.13 of 10, simulated 95% range 5-10; 20.2 of 32.)
4. For X6, why is the invariance tolerance 0.05 on the raw scale for every metric? What is each metric's between-piece SD on this material, and would an equivalence bound tied to it (TOST) change any verdict?
5. Who performed the 'independent verification' of X8 (App. G.8)? If it was another session of the same LLM coding agent under the same direction, please describe it as a separate re-execution rather than independent verification.
6. Will the X1-X7 run outputs (out/paper-exp/run1 and posthoc) and the X8 raw data be deposited with a persistent identifier together with the pinned source, and can the build be reproduced without Visual Studio 2026 (for example from the CI's Visual Studio 2022 toolchain)?
7. Deviation 18 notes that CI (Visual Studio 2022) and local builds (Visual Studio 2026) pass the same pinned-hash tests. Which tests, over how many outputs? Is this not already a small cross-compiler result for C20?
8. protocol.md requires that 'pilot variance informs prospective sample size'. Was any sample-size or sensitivity analysis done for the 24 briefs, the 6 strategies of X3 or the 10-candidate pools of X7, and if not, why is this not a deviation?

## Grade proposals

A-D rubric of the spec Clarifications (grade proposed by this referee for the claim as currently worded).

| Claim | Grade and reason |
|---|---|
| C02 | B: direct but few, unreplicated studies, each against one or two flat baselines; listening evidence uses few selected stimuli per model and heterogeneous protocols; the claim already says this, so every major objection is answered. |
| C06 | B: direct evidence is outside music (code, QA, planning) plus one music preprint; the claim is narrowed appropriately; in-domain repair data (X8) exist but are uncontrolled. |
| C13 | B: the 'diagnostic' thesis is well supported; the concession clause ('commonly rank in the listeners' direction') and 'X6 checked five' need narrowing (stats-02, stats-05), after which no major objection is open. |
| C14 | C: the claim survives only as a conditional; the paper's own X7 did not meet the condition, the non-dominated count equals the independence expectation, and the planned rerun as designed cannot meet it either (stats-01). |
| C16 | C: for MidiGenesis the claim holds by construction (design rationale), X3 showed a silent integer truncation and a 0-0.5 dead zone, and the learned-generator evidence does not transfer. |
| C20 | B: direct large-scale evidence on dependency failures; X1 is measured repeatability on one machine; 'inspectable' needs deposited outputs (stats-07) and the terminology should be fixed (stats-08). |

## Recommendation

**Major revision** (from the methods and reproducibility lens). The candour of the method and results sections is a real strength and most standard objections are already answered. The revision needed is bounded: redesign the X7 rerun so it can test C14 (stats-01), narrow C13's concession and its "X6 checked five" wording (stats-02, stats-04), take the parser comparison out of the abstract and name the tuning set (stats-03), and either deposit the run outputs with a persistent identifier or narrow C20's "inspectable" (stats-05).

## Candidates

| Work | Type, access | Locator | Side, target, directness | How found |
|---|---|---|---|---|
| arxiv:2612.00553 Aria-Structure: Methods for Structural Reasoning in Music (Dario Soatto et al., 2026) | preprint, full_text | Sec 2.4 (Evaluation), Sec 3 (Results), Table 1 | support, C13-R1, direct | cites:W4397028279 |
| arxiv:2509.00051 A Survey on Evaluation Metrics for Music Generation (Faria Binte Kader et al., 2025) | preprint, full_text | Abstract; Sec 4.1 'Limitations of Symbolic Music Evaluation'; Sec 4.3 | support, C13-R1, indirect | cites:W4417150325 |
| arxiv:2611.21809 Evaluating the Evaluation of Music Generation Models with Generative Psychometrics (Joao Carlos Santana Silveira et al., 2026) | preprint, full_text | Sec 1-2 (protocol variation); Sec 3.1 (Item Collection) | contrary, C02-R1, indirect | search:listening test methodology music generation subjective evaluation |
| doi:10.1177/1948550617697177 Equivalence Tests: A Practical Primer for t Tests, Correlations, and Meta-Analyses (Daniel Lakens et al., 2017) | journal, full_text | Abstract; Introduction (TOST procedure, equivalence bounds from the smallest effect size of interest) | contrary, C13-R1, indirect | lookup:doi:10.1177/1948550617697177 (reviewer-known work, resolved with oa.py get) |
| doi:10.3389/fninf.2017.00076 Reproducibility vs. Replicability: A Brief History of a Confused Terminology (Hans Ekkehard Plesser et al., 2018) | journal, full_text | Sections on Claerbout, ACM and Goodman terminologies; Table 1 | support, C20-R1, indirect | lookup:doi:10.3389/fninf.2017.00076 (reviewer-known work, resolved with oa.py get) |

- **arxiv:2612.00553**: An offline symbolic return metric (similarity to the opening theme minus similarity to a random theme from another piece) tracked three musically trained raters' pooled yes-rates at Spearman 0.84 (exact permutation p = 0.014, n = 7 methods); rater agreement on the pairwise study was moderate (Cohen's kappa 0.41). One variant returned reliably (67% offline, 58% human return) yet won about half of its pairwise preferences (0.46); the authors conclude that returning and returning musically are not the same. Preprint; 7 methods, 3 raters.
- **arxiv:2509.00051**: The survey (a position-type review, no new measurement) states that symbolic evaluation lags audio evaluation in standardisation and depth, relies on simple feature measures that may miss quality and its correlation with perception, and lacks standard benchmarks and validated features; it lists poor correlation between objective metrics and human perception among the major limitations.
- **arxiv:2611.21809**: Of 648 ISMIR papers 2020-2025, 150 concerned music generation; only 5 of the 150 provided working links to their original listening-test questionnaires, and participant numbers, rating scales and evaluation dimensions varied widely, which the authors say hinders reproduction and comparison of subjective evaluations.
- **doi:10.1177/1948550617697177**: A non-significant result does not show that an effect is absent; equivalence tests (two one-sided tests) with bounds set in advance from the smallest effect size of interest can statistically reject effects large enough to matter, and bounds can be set on standardised effect sizes. Methodological source; relevant to X6's single absolute invariance tolerance across metrics with different scales.
- **doi:10.3389/fninf.2017.00076**: In ACM terminology, repeatability is the same team with the same experimental setup, replicability a different team with the same setup, and reproducibility a different team with a different setup; Claerbout's 'reproducing' means running the same software on the same data, and Goodman et al.'s 'methods reproducibility' corresponds to ACM repeatability. The terms conflict across communities, so a paper should define them.

## Search record

- Tool: `python -I -X utf8 tools/oa.py --who stats ...` (17 logged calls: 9 free `get` lookups, 5 `cites` at 0.0001 USD, 3 `search` at 0.001 USD). Spend for `stats` from `oa.py budget`: **0.0035 USD** of the 0.10 cap; pass total after this report 0.027 USD; daily remaining 0.1824 USD. No refusals.
- Chase seeds (`cites`, newest first, page 1): W4417150325 (Huang et al. 2025, metric-human alignment; run twice, see note), W4416159176 (Lehmkuhl et al. 2025; 3 citing works, none relevant), W4397028279 (Wang et al. 2024 whole-song hierarchy; led to Aria-Structure), W3137174954 (Trisovic et al. 2022; 211 citing works, page 1 gave nothing stronger than the counted links).
- Keyword searches (3): "listening test methodology music generation subjective evaluation" (found Silveira et al. 2026); "symbolic music structure metric validation human ratings" (nothing new beyond the Kader survey); "expected number of Pareto optimal points random vectors" (no usable hit; the expectation in stats-01 is computed directly from the closed form for independent continuous objectives and checked by a 20,000-draw simulation).
- Lookups without chase: Lakens 2017 and Plesser 2018 (reviewer-known methodological sources), Judd et al. 2012 and Westfall et al. 2014 (stimuli as a random factor; no open-access copy, not read, not listed as candidates), Ding 2026 (identity only).
- Full texts read (out/rp179/stats/): arXiv 2612.00553, 2611.21809, 2509.00051 (pdftotext -layout); Plesser 2018 (Frontiers PDF); Lakens 2017 (Europe PMC full-text XML). An IASSIST Quarterly article on repository re-execution returned HTML instead of a PDF and was not used.
- Note for the lead: `oa.py` crashed with a UnicodeEncodeError when printing non-cp1252 titles on the Windows console (the first `cites` on W4417150325 was charged and then repeated); running it as `python -I -X utf8` avoids this.
