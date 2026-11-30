# Research: MG-270 Originality and diversity

## Existing code inspected

- `analysis.h` MG-085: `fingerprint(melody, n=6)` hashes (interval, duration-ratio class) 6-grams; `screenOriginality`
  reports overlap = shared hashed grams / reference grams against a provenance-checked `ReferenceCorpus`.
  Kept unchanged (frozen behaviour, used by existing tests). Gaps: durations instead of onset intervals
  (legato vs staccato changes the fingerprint), hashes (collision risk, opaque to an oracle), no match
  locations, no batch diversity, no coverage.
- Melody line policy in `metric_families.h` (skyline) reused conceptually; the new fingerprint covers every
  pitched track so accompaniment reuse is also found.

## Sources

- **Doraisamy & Rueger 2003**, "Robust polyphonic music retrieval with n-grams", Journal of Intelligent
  Information Systems 21(1) 53-70, DOI 10.1023/A:1023553801115 (Crossref checked 2026-11-30). Claim used:
  n-grams of pitch intervals combined with ratios of successive inter-onset intervals give transposition-
  and tempo-invariant indexing units for symbolic music. Limitation: designed for retrieval ranking, not a
  similarity scale; quantization of ratios trades robustness against discrimination.
- **Naeem, Oh, Uh, Choi & Yoo 2020**, "Reliable fidelity and diversity metrics for generative models", ICML
  2020, PMLR 119:7176-7185 (proceedings page checked). Claim used: coverage = fraction of real (reference)
  samples whose k-nearest-neighbour ball contains at least one generated sample; robust to outliers in the
  generated set. Our adaptation: k = 1, Jaccard distance on fingerprint sets, strict ball (see spec) because
  set distances saturate at 1. Limitation: the paper works in embedding spaces of many samples; with few
  references coverage is coarse.
- **Yang & Lerch 2020**, "On the evaluation of generative models in music", Neural Computing and
  Applications 32(9) 4773-4784, DOI 10.1007/s00521-018-3849-7 (Crossref checked). Claim used: generative-music
  evaluation should report intra-set and inter-set distances (diversity within outputs and relation to
  training/reference data) rather than single scores. Limitation: their features are different (pitch/rhythm
  histograms); we use fingerprints for overlap.

Register note: sources cited here; adding them to the shared source register is left to the lead's register pass.

## Decisions

- Units of 4 steps (6 notes): short enough to find shared motifs, long enough that common scale fragments
  rarely collide; documented, configurable.
- Rhythm class round(2 log2 ratio) clamped -6..6 (half-octave ratio steps): 1:1, ~1.41, 2, 2.83, 4 ...
- Set semantics (Jaccard), explicit token tuples instead of hashes (exact, inspectable, oracle-friendly).
- Duplicate threshold 0.8 default; coverage k = 1.
- Rejected: edit-distance alignment (quadratic per pair, harder to oracle); audio fingerprints (out of scope:
  symbolic only); reuse of MG-085 hashes (opaque, duration-based).

## What the measures cannot say

Similarity to the project's own references or within a batch is a measurement of shared symbolic units.
It is not a legal determination of originality, infringement or non-infringement, does not compare with
any outside music, ignores harmony-only, timbre and lyric similarity, and short common figures (scales,
arpeggios) can match between independently written pieces.

## Worked values

Original melody M of 24 quarter notes with all 19 units distinct: M vs M+5, M with every tick doubled, M
under a 90 BPM tempo map: similarity 1. Half overlap H = first 12 notes of M then 12 notes from a disjoint
interval vocabulary: shared units = those inside notes 0..11 = 12 - 5 = 7, |H| = 19, Jaccard 7 / (19 + 19 - 7)
= 7/31. Unrelated U (disjoint vocabulary): 0.
