# Blind listening protocol and tooling (MG-284)

This document describes how the owner prepares, runs and exports a blind listening study that follows the frozen
preregistration [preregistration-v1.json](preregistration-v1.json) (MG-145). The tooling lives in the Qt-free core:
`include/midigenesis/analysis/blind_listening.h` (namespace `mg::blind`), tested by
`tests/unit/test_blind_listening.cpp`.

**No study has been run. No participants exist. No ratings exist.** The tool creates rater slots, never
participants, and never writes [human-evidence.json](human-evidence.json), which stays `pending` until the owner
records an owner-run study there.

## 1. Design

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

## 2. Stimuli: same instruments, same length, matched loudness

`prepareStimulus` renders each (arm, prompt, seed) piece with the project's single offline renderer
(instrument-set id `midigenesis-osc-v1`, General MIDI program map of the piece), trims or pads it to the trim
length, applies the fade, and scales it so its RMS over the whole stimulus equals the target. If that gain would
push the peak above the ceiling, the gain is lowered to the ceiling and the stimulus is marked `peakLimited`.
Loudness here is **RMS**, not an ITU-R BS.1770 loudness measurement. A silent piece cannot be matched
(`blind.silent_stimulus`).

`buildStudy` refuses incomplete or duplicated (arm x prompt x seed) sets (`blind.incomplete_set`), mixed
instrument sets (`blind.mixed_instruments`) and unequal lengths (`blind.unequal_length`).

## 3. Blinding

Each stimulus gets a random 6-character code from the randomization seed, drawn from `CDFGHJKLMNPQRTVWXY3479`
(no vowels and no 0/1/2/5/6/8, so a code cannot spell an arm id). The manifest names only codes, files,
durations, RMS values, WAV hashes, prompts and schedules. The key (code to arm, prompt, seed, gain) is written
separately to `sealed/key.json` and is opened only after every rating form is locked, as the preregistration
requires.

## 4. Order

Each rater slot gets its own order. In the preregistered `independent` mode the order is a seeded shuffle per
rater, rebuilt where necessary so that no two consecutive stimuli share a prompt. If no such order exists (one
prompt holds more than half of the stimuli) the design is refused (`blind.order_infeasible`). The package reports
each arm's mean position and the largest deviation from the centre as a counterbalancing diagnostic.

`reverse_pairs` gives every second rater the reversed order of the previous one, which balances positions exactly
over each pair. It is **not** the preregistered procedure: using it in the study requires a new preregistration
version first.

## 5. Files

`writeStudyPackage(pkg, dir)` writes:

- `manifest.json` (`midigenesis.blind-listening-manifest` v1): codes, files, durations, RMS, hashes, prompts,
  schedules, scales, loudness method, instrument set, `participants: []`, rater slot count;
- `stimuli/<code>.wav` (16-bit PCM);
- `forms/<rater>.csv`: one blank form per rater slot;
- `sealed/key.json` (`midigenesis.blind-listening-key` v1).

## 6. Rating forms

Each form lists, in the rater's order, position, code, file and prompt text, with empty cells for the two
preregistered 7-point scales:

- R1: How coherent does this piece sound as a whole?
- R2: How well does this piece match its written description?

The header carries `# provenance: owner-run`. Forms filled for software testing must say
`# provenance: synthetic-test`. `parseFilledForm` refuses blank or partial forms, rows of another rater, codes
out of position, ratings outside 1..7 and any other provenance (`blind.bad_form`).

## 7. Data export

`exportData` joins the key with the ratings only when every rater slot has a complete form
(`blind.not_locked` otherwise; `blind.duplicate_rater` for two forms of one slot). It writes long-format CSV
(`rater,position,code,arm,prompt,seed,R1,R2`) and JSON (`midigenesis.blind-listening-data` v1) with the
provenance (`owner-run`, `synthetic-test` or `mixed`) and `humanEvidenceEligible`, which is true only when every
form is owner-run. Synthetic or mixed exports say that they are not human evidence. If a rater drops out, the
owner rebuilds the package with the actual number of slots before unsealing; partial unsealing is not supported.

## 8. Analysis plan (restated from preregistration v1, unchanged)

- Per comparison in the preregistration (A1 vs A0, A2 vs A1, A3 vs A1, A4 vs A1): Wilcoxon signed-rank test on the
  paired (prompt, seed) differences, alpha 0.05. The preregistration does not fix how ratings of several raters are
  combined into one value per stimulus; the export keeps every rating so MG-285 can state that choice (for example
  the rater mean) before unsealing, as a new preregistration version if needed.
- Holm step-down correction across the primary comparisons.
- Matched-pairs rank-biserial effect sizes with bootstrap confidence intervals (10 000 resamples, seed 20261130).
- R2 and the metric outcomes O2, O4 and O5 are secondary and exploratory.
- Inter-rater agreement may be reported descriptively (register S040); it is not a preregistered test.

The statistics themselves belong to the owner-run study (MG-285); this feature only prepares and exports data.

## Sources

Register entries S037 (ITU-R BS.1534-3) and S038 (ITU-R BS.1116-3) inform blind presentation, randomized order
and level alignment; S034 informs caution about listening-based evaluation of generative music; S040 informs
later reliability reporting. No new sources were added.
