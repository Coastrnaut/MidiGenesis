# Research: MG-266 Form and recurrence metrics

| Requested | Closest existing metric | Decision |
|---|---|---|
| transposition-normalized self-similarity matrix | none (`longform.repetition_balance`: exact per-track one-bar strings) | `formSelfSimilarityMatrix` (Jaccard of transposition-normalized bar material, all pitched parts) + `form.self_similarity_mean` |
| repeated block coverage | `interval.longest_repeat` (melody interval length) | `form.repeated_block_coverage`: bars inside repeated runs of >= 2 identical bars |
| section contrast | `arrangement.section_contrast` (density CV, order-free) | `form.section_contrast`: material dissimilarity of consecutive sections |
| motif recurrence | `melody.motif_recurrence` (exact melody interval 4-grams) | `form.motif_recurrence`: bars recurring with similarity >= 0.75 anywhere (all pitched parts, transposed) |
| boundary novelty | none | `form.boundary_novelty`: 2+2-bar checkerboard novelty at declared section starts; curve `formNoveltyCurve` |
| phrase-length distribution | `melody.phrase_development` (fixed 2-bar segments) | `phraseLengths` + `form.phrase_length_entropy` |

## Sources (register IDs)

- **S028 Foote 2000** - novelty from a checkerboard kernel along the diagonal of a self-similarity matrix
  (method as described in the FMP notebook). Decision: unweighted 2+2-bar kernel on the symbolic bar SSM;
  limitation: kernel size dependence (documented), detects but does not label repeats.
- **S029 Muller, FMP (2021)** - SSM, novelty and recurrence concepts. Notebooks CC BY-NC-SA: no text or code
  copied; definitions re-derived.
- **S017 Caplin 1998** and **S011 Herremans & Chew 2019** - phrase and repeated-pattern vocabulary; no
  template is imposed (non-goal: no form labelling).
- Limitation (primary literature is audio-centric): symbolic adaptation is ours; values are uncalibrated
  (MG-273) and more repetition is not better.

## Decisions

- **Transposition normalization** relative to the lowest onset pitch of each bar: exact for transposed
  repeats; a bar whose bass note changes register changes its material (documented limitation).
- **Jaccard** keeps similarity in 0..1 with 1 only for identical material, which makes "identical bar"
  exact for block detection.
- **Blocks** need >= 2 bars so a single repeated bar (already covered by recurrence) does not count.
- **Cap** 256 bars (65,536 comparisons): a 256-bar piece at 120 BPM 4/4 is 8.5 minutes; longer pieces are
  analysed from the start and the explanation says so.
- **Novelty at declared boundaries** instead of peak picking: the metric answers "do the declared sections
  change material?"; the full curve is exposed for peak analysis.
- **Phrase break** = rest of at least one beat on the melody line (simple, meter aware).

## Worked values (independent arithmetic, scratch script)

AABA: A bars = {(0,0),(4,4),(8,7)} + unique (12, 9+k); B bars = {(2,0),(6,3),(10,5)} + unique (14, 7+k);
within-section different bars 3/5 = 0.6, equal bars 1, A vs B 0. Mean similarity 48/120 = 0.4; coverage
12/16 = 0.75; recurrence 12/16 = 0.75; novelty at 4, 8, 12 = 0, 0.6, 0.6 (mean 0.4); section contrast
(0.3 + 1 + 1)/3. Shuffled control a0 b0 a0 a3 b3 b1 a1 a3 a2 a3 a1 a2 a0 b2 a2 a1 (no repeated adjacent
pair): mean 0.4, recurrence 0.75, coverage 0, novelty (0.6 - 0.1 + 0)/3 = 1/6.
