# Round-2 experimental protocol (MG-145)

This protocol fixes how round-2 improvements will be judged. It was written before any round-2 tuning
(MG-273 onward). `mg_repo_check protocol` enforces it, and CTest runs that check as `governance.protocol`
and `governance.protocol_negative`.

| File | Content |
|---|---|
| [preregistration-v1.json](preregistration-v1.json) | Hypotheses H1–H4; outcomes O1–O7; arms A0–A4; blinding; sample size; analysis plan; holdout commitment; tuning paths. **Frozen.** |
| [index.json](index.json) | Version index. A frozen version records its SHA-256, and any later edit fails the check. |
| [prompts/tuning.json](prompts/tuning.json) | 30 original prompts (P001–P030) that tuning may use. |
| [prompts/holdout.json](prompts/holdout.json) | 10 original prompts (P031–P040), sealed by the SHA-256 in the preregistration. |
| [human-evidence.json](human-evidence.json) | Listening-study record. Status **pending**: there are no results. |
| [tuning/](tuning/) | Where tuning notes go. Scanned for holdout leaks. |
| [Blind listening protocol and tooling](#blind-listening-protocol-and-tooling-mg-284) | MG-284 blind listening procedure and tooling (stimulus preparation, blinding, order, forms, export). No study has been run. |
| [preregistration-v2.json](preregistration-v2.json) | **Draft** version 2 (MG-285): v1 unchanged plus the rater-combination rule, test and bootstrap details, the fixed 12-cell Holm family, exploratory and usability scales and the human-study size. Must be frozen before any rating is collected. |
| [human-study/](human-study/) | MG-285 study package (information sheet, consent, instructions, questionnaire, session plan, analysis, sample size) and status.json (**owner-blocked**: no participants, no ratings). |

## Design in brief

- **Arms:**
  - A0 is the round-1 reference engine.
  - A1 is the round-2 offline system.
  - A2 is A1 without critique iteration (ablation).
  - A3 is A1 without MGL planning (ablation).
  - A4 is A1 with the optional Claude planner. It runs only after the owner gives consent and sets credentials and a budget (MG-167..181).
- **Outcomes:**
  - The metric outcomes are conformance metrics from the registry, which have a stated direction. Descriptors are never used as quality outcomes.
  - The human outcomes are 7-point ratings for coherence and for how well a piece matches its description.
- **Analysis:**
  - Wilcoxon signed-rank on the paired differences for each prompt and seed, with alpha 0.05.
  - Holm step-down correction across the primary comparisons.
  - Rank-biserial effect sizes with bootstrap CIs (10 000 resamples, seed 20261130).
  - Secondary outcomes are exploratory.
- **Sample size:** 10 holdout prompts × 3 seeds gives 30 pairs per comparison. This is a planning default, not a power analysis; MG-285 must justify the size of the human study.
- **Blinding:**
  - Arm labels are replaced with random codes.
  - Order is randomised for each rater.
  - All arms use the same renderer, are trimmed to the same length and are loudness-matched.

## Rules the checker enforces

1. A frozen version never changes. Any amendment is a new version that names its predecessor and gives a rationale.
2. Tuning and holdout prompts are disjoint by identifier and by normalised text. There are at least 40 prompts, and at least 25% are held out.
3. The holdout file must match the hash committed in every frozen version.
4. No declared tuning path may contain a holdout identifier or holdout prompt text.
5. Every outcome must name a registered metric or a defined rating scale.
6. A reproducibility manifest must pin the source revision, the frozen preregistration version, the arm, the prompt, the seed, the engine and metric-registry versions, and the output hashes. Validate one with `mg_repo_check protocol manifest FILE`.
7. The human-evidence record contains only owner-run studies. While it is pending it must contain nothing.

## Limitations

- The repository is public, so the holdout is sealed by procedure (the hash commitment and leak checks), not by secrecy.
- The lead session froze version 1 under the owner's standing autonomous instruction. That is not an owner approval, and the owner may supersede it with version 2.
- **No listening results exist.** Blind listening (MG-284) and the human study (MG-285) are owner-run, and no project document reports human ratings.
- The Holm (1979) citation is not in the research register; its primary page could not be verified here. The procedure is defined explicitly above. S087 (Nosek et al. 2018) supports preregistration in general.
- MG-285 added Wilcoxon (1945, S114), Efron (1979, S115) and Kerby (2014, S116) to the register; Holm (1979) is still unregistered for the same reason.
- The human study (MG-285) is owner-blocked: the package and the analysis exist and are verified on synthetic data only.

<!-- The parts below were pages of their own until 12 December 2026; their text is unchanged except for heading levels and links. -->

## Blind listening protocol and tooling (MG-284)

This document describes how the owner prepares, runs and exports a blind listening study that follows the frozen
preregistration [preregistration-v1.json](preregistration-v1.json) (MG-145). The tooling lives in the Qt-free core:
`include/midigenesis/analysis/blind_listening.h` (namespace `mg::blind`), tested by
`tests/unit/test_blind_listening.cpp`.

**No study has been run. No participants exist. No ratings exist.** The tool creates rater slots, never
participants, and never writes [human-evidence.json](human-evidence.json), which stays `pending` until the owner
records an owner-run study there.

### 1. Design

The owner fills a `StudyDesign`:

| Field | Meaning | Limits |
|---|---|---|
| prompts | prompt ids and original texts; for the human study these are the preregistered holdout prompts, supplied by the owner when the study runs | 1..200 |
| arms | arm ids from the preregistration (for example A0, A1) | 2..8 |
| seeds | generation seeds per arm and prompt | 1..10 |
| raters | rater slots R001, R002, ... (placeholders, no personal data) | 1..500 |
| trimSeconds | every stimulus is cut (or padded) to exactly this length | 1..600 s |
| fadeOutSeconds | linear fade at the cut | 0..5 s, shorter than the trim |
| targetRmsDbfs / peakCeilingDbfs | loudness target and peak ceiling | -60..-6 / -20..0 dBFS |
| randomizationSeed | seeds codes and orders | any |
| order | `independent` (preregistered) or `reverse_pairs` | |

The tool and its tests never read the sealed holdout file. Tests use original test prompts written for the test.

### 2. Stimuli: same instruments, same length, matched loudness

`prepareStimulus` renders each (arm, prompt, seed) piece with the project's single offline renderer
(instrument-set id `midigenesis-osc-v1`, General MIDI program map of the piece), trims or pads it to the trim
length, applies the fade, and scales it so its RMS over the whole stimulus equals the target. If that gain would
push the peak above the ceiling, the gain is lowered to the ceiling and the stimulus is marked `peakLimited`.
Loudness here is **RMS**, not an ITU-R BS.1770 loudness measurement. A silent piece cannot be matched
(`blind.silent_stimulus`).

`buildStudy` refuses incomplete or duplicated (arm x prompt x seed) sets (`blind.incomplete_set`), mixed
instrument sets (`blind.mixed_instruments`) and unequal lengths (`blind.unequal_length`).

### 3. Blinding

Each stimulus gets a random 6-character code from the randomization seed, drawn from `CDFGHJKLMNPQRTVWXY3479`
(no vowels and no 0/1/2/5/6/8, so a code cannot spell an arm id). The manifest names only codes, files,
durations, RMS values, WAV hashes, prompts and schedules. The key (code to arm, prompt, seed, gain) is written
separately to `sealed/key.json` and is opened only after every rating form is locked, as the preregistration
requires.

### 4. Order

Each rater slot gets its own order. In the preregistered `independent` mode the order is a seeded shuffle per
rater, rebuilt where necessary so that no two consecutive stimuli share a prompt. If no such order exists (one
prompt holds more than half of the stimuli) the design is refused (`blind.order_infeasible`). The package reports
each arm's mean position and the largest deviation from the centre as a counterbalancing diagnostic.

`reverse_pairs` gives every second rater the reversed order of the previous one, which balances positions exactly
over each pair. It is **not** the preregistered procedure: using it in the study requires a new preregistration
version first.

### 5. Files

`writeStudyPackage(pkg, dir)` writes:

- `manifest.json` (`midigenesis.blind-listening-manifest` v1): codes, files, durations, RMS, hashes, prompts,
  schedules, scales, loudness method, instrument set, `participants: []`, rater slot count;
- `stimuli/<code>.wav` (16-bit PCM);
- `forms/<rater>.csv`: one blank form per rater slot;
- `sealed/key.json` (`midigenesis.blind-listening-key` v1).

### 6. Rating forms

Each form lists, in the rater's order, position, code, file and prompt text, with empty cells for the two
preregistered 7-point scales:

- R1: How coherent does this piece sound as a whole?
- R2: How well does this piece match its written description?

The header carries `# provenance: owner-run`. Forms filled for software testing must say
`# provenance: synthetic-test`. `parseFilledForm` refuses blank or partial forms, rows of another rater, codes
out of position, ratings outside 1..7 and any other provenance (`blind.bad_form`).

### 7. Data export

`exportData` joins the key with the ratings only when every rater slot has a complete form
(`blind.not_locked` otherwise; `blind.duplicate_rater` for two forms of one slot). It writes long-format CSV
(`rater,position,code,arm,prompt,seed,R1,R2`) and JSON (`midigenesis.blind-listening-data` v1) with the
provenance (`owner-run`, `synthetic-test` or `mixed`) and `humanEvidenceEligible`, which is true only when every
form is owner-run. Synthetic or mixed exports say that they are not human evidence. If a rater drops out, the
owner rebuilds the package with the actual number of slots before unsealing; partial unsealing is not supported.

### 8. Analysis plan (restated from preregistration v1, unchanged)

- Per comparison in the preregistration (A1 vs A0, A2 vs A1, A3 vs A1, A4 vs A1): Wilcoxon signed-rank test on the
  paired (prompt, seed) differences, alpha 0.05. The preregistration does not fix how ratings of several raters are
  combined into one value per stimulus; the export keeps every rating so MG-285 can state that choice (for example
  the rater mean) before unsealing, as a new preregistration version if needed.
- Holm step-down correction across the primary comparisons.
- Matched-pairs rank-biserial effect sizes with bootstrap confidence intervals (10 000 resamples, seed 20261130).
- R2 and the metric outcomes O2, O4 and O5 are secondary and exploratory.
- Inter-rater agreement may be reported descriptively (register S040); it is not a preregistered test.

The statistics themselves belong to the owner-run study (MG-285); this feature only prepares and exports data.

### Sources

Register entries S037 (ITU-R BS.1534-3) and S038 (ITU-R BS.1116-3) inform blind presentation, randomized order
and level alignment; S034 informs caution about listening-based evaluation of generative music; S040 informs
later reliability reporting. No new sources were added.

## Human evaluation study package (MG-285)

**Status: owner-blocked. No study has been run. No participant exists. No rating exists.** The machine-readable
record is [status.json](human-study/status.json); `mg_repo_check protocol` refuses a status record that claims participants,
ratings or results while the study is not collected, and [../human-evidence.json](human-evidence.json) stays
`pending` until the owner records an owner-run study there.

This folder holds everything the owner needs to run the listening study with volunteers. The procedure follows the
frozen preregistration [../preregistration-v1.json](preregistration-v1.json) and the **draft**
[../preregistration-v2.json](preregistration-v2.json), which adds the details v1 leaves open (how raters are
combined, test details, the Holm family, the bootstrap, exploratory and usability scales, sample size). Version 2
must be frozen before the first rating is collected.

### 1. Information sheet (read to or by every volunteer)

> **What this is.** You are invited to listen to short pieces of computer-generated music made by MidiGenesis, an
> open-source music program, and to rate them. Some pieces come from different versions of the program. You will
> not be told which version made which piece.
>
> **What you do.** You listen to about 120 excerpts of 15 to 20 seconds each, in an order made for you, and answer
> seven short questions per excerpt on a scale from 1 to 7. If you have also used the program, you answer five
> questions about using it. The session takes about 60 to 75 minutes with a break in the middle. You can pause at
> any time.
>
> **What is recorded.** Only your ratings, under a code such as R004. Your name, contact details or any other
> personal information are not written on the form or stored with the ratings. Ratings stay on the owner's
> computer; the program never uploads them.
>
> **Voluntary.** Taking part is voluntary. You can stop at any time without giving a reason. If you stop before all
> forms are locked, your form is removed and not used. After the forms are locked and the results are computed, your
> ratings cannot be separated from the summary any more, because the form carries no name.
>
> **Risks.** Listening at a comfortable volume carries no known risk. Set the volume before you start and lower it
> whenever you like.
>
> **Use of results.** The anonymous ratings and the computed summary may be published in the project repository.
>
> **Questions.** Ask the person running the session before, during or after it.

The package does not claim approval by any ethics committee or institution. The owner decides who takes part and is
responsible for any local ethics or data-protection requirement that applies.

### 2. Consent

Before the first excerpt the person running the session asks:

> I have read (or heard) the information sheet. I understand that taking part is voluntary, that I can stop at any
> time, and that only my anonymous ratings are kept. I agree to take part. **Yes / No**

Only after a clear "yes" does the owner write `yes` after `# consent:` in that volunteer's form. A form whose consent
line is not `yes` is refused (`study.no_consent`) and none of its ratings are used. A signed paper consent, if the
owner wants one, stays outside the repository.

### 3. Instructions for listeners

1. Use headphones or the same speakers for the whole session; set a comfortable volume during the first two
   excerpts and do not change it afterwards unless it becomes uncomfortable.
2. Listen to each excerpt completely before answering. You may replay an excerpt once.
3. Read the description shown next to each excerpt; one question asks how well the music matches it.
4. Answer every question with a whole number from 1 (not at all) to 7 (completely). There are no right answers.
5. Rate each excerpt on its own; do not try to guess which program version made it.
6. Take the break after the first half.

### 4. Questionnaire

Per excerpt (all 7-point, 1 = not at all, 7 = completely):

| Id | Question | Role | Dimension |
|---|---|---|---|
| R1 | How coherent does this piece sound as a whole? | primary (O6, preregistered v1) | coherence |
| R2 | How well does this piece match its written description? | secondary (O7, preregistered v1) | description match |
| X1 | How memorable and well shaped is the melody? | exploratory (O8, v2) | melody |
| X2 | How strongly does the rhythm make you want to move with it? | exploratory (O9, v2) | groove |
| X3 | How clearly does this piece express a mood or feeling? | exploratory (O10, v2) | emotion |
| X4 | How well do the instruments and parts fit together? | exploratory (O11, v2) | arrangement |
| X5 | How much do you like this piece overall? | exploratory (O12, v2) | overall preference |

Once per session, only for volunteers who also used the application (otherwise `na`):

| Id | Question |
|---|---|
| U1 | How easy was it to describe the music you wanted? |
| U2 | How well did the result follow your description? |
| U3 | How easy was it to change or refine a result? |
| U4 | How easy was it to understand what the application was doing? |
| U5 | How likely are you to use the application again for this kind of task? |

All wording is original; no standardized questionnaire is copied. Usability answers are reported descriptively
(n, median, mean) and are not tested.

### 5. Session plan (owner)

1. Freeze preregistration v2: `mg_repo_check protocol freeze 2 --by <name>`.
2. Generate the arm outputs (A0..A3; A4 only with owner consent, credentials and budget) for the 10 holdout prompts
   x 3 seeds through the sealed final-evaluation procedure of the comparative benchmark (MG-286). Nothing in this
   folder reads the holdout file.
3. Build the blinded package with the MG-284 tooling (`blind::buildStudy`, `writeStudyPackage`): 15 to 20 s per
   stimulus, same renderer and instrument set, RMS-matched, one order per rater slot.
4. Write one extended form per rater slot with `study::extendedFormCsv` (columns R1, R2, X1..X5, a consent line and
   a usability row).
5. Run the sessions (about 120 stimuli for four arms; two halves with a break). Fill each form with the volunteer's
   answers and their consent.
6. When every form is complete, import them with `study::parseExtendedForm`, join them with `study::ratingData`
   (refuses missing consent, incomplete or duplicate forms), save the ratings with `study::ratingDataToJson`.
7. Run `study_tool analyze ratings.json report.json`, then record the owner-run study in `human-evidence.json`
   (status `collected`, provenance `owner-run`, preregistration version 2) and set [status.json](human-study/status.json) to
   `collected`.

If a volunteer withdraws before step 6, rebuild the package with the remaining rater slots (MG-284 does not support
partial unsealing).

### 6. Analysis (preregistered; implemented and verified on synthetic data only)

`include/midigenesis/analysis/paired_stats.h` and `include/midigenesis/analysis/human_study.h`:

- **Rater combination (v2):** one value per stimulus = mean over all locked raters; the median is reported as a
  sensitivity analysis.
- **Test:** Wilcoxon signed-rank (Wilcoxon 1945, register S114) on paired (prompt, seed) differences treatment minus
  reference; zeros dropped and counted; mid-ranks for ties; exact two-sided p from the permutation distribution of the
  observed ranks (normal approximation only above 300 non-zero pairs).
- **Correction:** Holm step-down over the 12 preregistered primary cells (O1, O3, O6 x four comparisons); cells
  without data count as p = 1 so the family size is fixed before data exist. Holm (1979) is not in the research
  register because no verifiable record was found here; the procedure is stated in full in the preregistration.
- **Effect size:** matched-pairs rank-biserial r = (W+ - W-) / (W+ + W-) (simple difference formula, Kerby 2014,
  register S116).
- **Interval:** percentile bootstrap (Efron 1979, register S115) over (prompt, seed) pairs, 10 000 resamples, seed
  20261130, Hyndman-Fan definition-7 quantiles (S110).
- **Report:** `midigenesis.study-report` v1 with provenance, label, pairs, excluded pairs, zeros, W+, W-, p, Holm
  decision, r and interval, the other combination as sensitivity, usability summary and limitations. Reports on
  synthetic or mixed data say "not human evidence".

Verification (no human data): hand-computed exact cases, an independent brute-force oracle
(`mg_oracle_stats check study` in `tests/oracles/stats/`, 2^n sign enumeration in exact integer arithmetic), synthetic data with a known shift
of 1 scale point (detected in at least 95% of 200 replications) and null data (rejection rate within 0.02..0.08 over
400 replications), byte-identical repeated reports.

### 7. Sample size

Planning by simulation (`study_tool power`, 2000 replications each, seed 20261130). Assumptions, not data: pair SD
0.8, stimulus SD 0.6, rater bias SD 0.5, rating noise SD 0.8 scale points; 30 pairs; alpha 0.05 / 12 (first Holm
step, conservative). Monte Carlo standard error at most 0.011.

| True shift (scale points) | 4 raters | 8 raters | 12 raters |
|---|---|---|---|
| 0.50 | 0.33 | 0.41 | 0.43 |
| 0.75 | 0.77 | 0.86 | 0.88 |
| 1.00 | 0.97 | 0.99 | 0.99 |

Null shift (0.0), 8 raters: rejection rate 0.003. Decision (v2): at least 8 raters, target 12. Beyond about 8 raters
the 30 pairs, not the raters, limit what can be detected. Shifts below about 0.75 scale points will probably be
missed; a non-significant result is not evidence of no difference.

### 8. Limitations

- No result exists. Nothing here says anything about listeners.
- Volunteers chosen by the owner are not a random sample; prompts are original but few.
- Ratings are ordinal; the mean combination treats them as interval values (stated choice).
- The bootstrap resamples pairs, not raters, so rater-sampling uncertainty is not in the interval.
- Exploratory scales and usability answers are not used for claims.
- Inter-rater agreement may be reported descriptively (MG-287, register S040); it is not a preregistered test.

### Sources

Register entries S114 (Wilcoxon 1945), S115 (Efron 1979), S116 (Kerby 2014), S110 (Hyndman and Fan 1996), S087
(Nosek et al. 2018, preregistration), S037/S038 (listening-test conventions), S034, S040. Holm (1979) unregistered,
procedure stated explicitly.

## Tuning notes (MG-145)

Records of tuning decisions go here. Only tuning-set prompts (P001-P030) may be used; the checker
refuses any holdout identifier or holdout text in this directory and the other declared tuning paths.
