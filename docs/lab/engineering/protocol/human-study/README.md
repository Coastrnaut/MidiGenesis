# Human evaluation study package (MG-285)

**Status: owner-blocked. No study has been run. No participant exists. No rating exists.** The machine-readable
record is [status.json](status.json); `scripts/protocol_check.py` refuses a status record that claims participants,
ratings or results while the study is not collected, and [../human-evidence.json](../human-evidence.json) stays
`pending` until the owner records an owner-run study there.

This folder holds everything the owner needs to run the listening study with volunteers. The procedure follows the
frozen preregistration [../preregistration-v1.json](../preregistration-v1.json) and the **draft**
[../preregistration-v2.json](../preregistration-v2.json), which adds the details v1 leaves open (how raters are
combined, test details, the Holm family, the bootstrap, exploratory and usability scales, sample size). Version 2
must be frozen before the first rating is collected.

## 1. Information sheet (read to or by every volunteer)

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

## 2. Consent

Before the first excerpt the person running the session asks:

> I have read (or heard) the information sheet. I understand that taking part is voluntary, that I can stop at any
> time, and that only my anonymous ratings are kept. I agree to take part. **Yes / No**

Only after a clear "yes" does the owner write `yes` after `# consent:` in that volunteer's form. A form whose consent
line is not `yes` is refused (`study.no_consent`) and none of its ratings are used. A signed paper consent, if the
owner wants one, stays outside the repository.

## 3. Instructions for listeners

1. Use headphones or the same speakers for the whole session; set a comfortable volume during the first two
   excerpts and do not change it afterwards unless it becomes uncomfortable.
2. Listen to each excerpt completely before answering. You may replay an excerpt once.
3. Read the description shown next to each excerpt; one question asks how well the music matches it.
4. Answer every question with a whole number from 1 (not at all) to 7 (completely). There are no right answers.
5. Rate each excerpt on its own; do not try to guess which program version made it.
6. Take the break after the first half.

## 4. Questionnaire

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

## 5. Session plan (owner)

1. Freeze preregistration v2: `python -I scripts/protocol_check.py freeze 2 --by <name>`.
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
   (status `collected`, provenance `owner-run`, preregistration version 2) and set [status.json](status.json) to
   `collected`.

If a volunteer withdraws before step 6, rebuild the package with the remaining rater slots (MG-284 does not support
partial unsealing).

## 6. Analysis (preregistered; implemented and verified on synthetic data only)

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

## 7. Sample size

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

## 8. Limitations

- No result exists. Nothing here says anything about listeners.
- Volunteers chosen by the owner are not a random sample; prompts are original but few.
- Ratings are ordinal; the mean combination treats them as interval values (stated choice).
- The bootstrap resamples pairs, not raters, so rater-sampling uncertainty is not in the interval.
- Exploratory scales and usability answers are not used for claims.
- Inter-rater agreement may be reported descriptively (MG-287, register S040); it is not a preregistered test.

## Sources

Register entries S114 (Wilcoxon 1945), S115 (Efron 1979), S116 (Kerby 2014), S110 (Hyndman and Fan 1996), S087
(Nosek et al. 2018, preregistration), S037/S038 (listening-test conventions), S034, S040. Holm (1979) unregistered,
procedure stated explicitly.
