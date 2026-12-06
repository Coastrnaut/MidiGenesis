# Research: E02

## R1 Segmentation features and parameters
- Decision: per-bar per-channel onset counts (log1p, L2-normalised), cosine SSM, checkerboard novelty with a
  two-bar half-kernel (normalised by the in-range cells), peaks at or above the mean novelty, minimum two bars from any
  other boundary and either end, recurrence labels at cosine >= 0.95 to the most similar earlier segment.
- Rationale: chosen on the five genre fixtures (tests/fixtures/mgl/genres/*.mgl, their declared sections as the
  reference): boundary F1 1.0 (tolerance one bar), mean count-and-order score 0.6 over two seeds, the best of a grid of
  feature sets (channel, channel+velocity, channel+pitch class, pitch class) x half-kernel (2, 4) x threshold (0, 0.5,
  1 SD) x minimum segment (2, 4) x label threshold (0.85, 0.9, 0.95). Pitch-class features follow the chord cycle
  (period two to four bars) and split sections; instrumentation changes mark sections.
- Alternatives: pitch-class plus onset-grid bars with a two-bar kernel (first prototype) found two-bar periodic
  boundaries on every song (score 0). Tuning on the R6-004 songs was rejected (circular with the S3 test set). The R6-004
  dev results were looked at only after the parameters were fixed and changed nothing.

## R2 Ablation rewrites
- Decision: statement-level text rewrites (FR-002); flat energy = bar-weighted mean of each section's first ENERGY
  value (0.5 when absent); looped control repeats the first VERSE section (else the first section) round(total/bars)
  times.
- Rationale: mechanical, reviewable, frozen as files; all 24 R6-004 songs compile in every arm on the dev build.
- Alternatives: a workspace command per element (would need product changes; an experiment feature may not make them).

## R3 Statistics
- Decision: stats.wilcoxon_signed_rank p_greater (exact for n <= the package limit), stats.hodges_lehmann (percentile
  bootstrap, 10,000, seed 20261203), stats.tost_paired at margin 0.05, stats.auc_mann_whitney, stats.holm for the
  step-down flag, MDE by stats.mde over stats.power_wilcoxon at the achieved n.
- Rationale: methods named in the entry and registered in the multiplicity registry; MG-721's new helpers are not on
  main (divergence).

## R4 Key judged against an S3 brief
- Decision: the sidecar key "C major" parsed into tonic and mode and judged by corpus.key_met (major/minor family; a
  church mode by scale set).
- Rationale: one key rule across E02, E56 and E57.

## R5 Method notes (DEVIATIONS)
- Segmentation lives in scripts/experiments/e02/analysis.py, not scripts/r6/e02/segment_notes.py.
- `studio reproduce` writes no file: realisations from `studio snapshot` (same plan and seed), reproduce as the compile
  check.
- Registry metrics from `studio metrics` (mean over the seeds), not `studio analyze`.
