# Contract: `midigenesis/analysis/diversity.h`

```cpp
InvariantFingerprint invariantFingerprint(const Composition& c, int unitSteps = 4);
FingerprintComparison compareFingerprints(const InvariantFingerprint& a, const InvariantFingerprint& b);
Result<BatchDiversityReport> analyzeBatchDiversity(const std::vector<NamedComposition>& batch,
                                                   const std::vector<ReferencePiece>& references,
                                                   const DiversityOptions& options = {});
extern const char* const kSimilarityDisclaimer;
```

- Deterministic; pure functions of the inputs; no I/O.
- `metric_tool diversity` prints JSON: pairwise similarities of the batch (7 reference fixtures + `c_major_song` transposed +3 + `c_major_song` with all ticks doubled), per-item nearest/duplicate, duplicate rate, coverage against references {c_major_song, syncopated_expressive, dissonant_cluster, reference_trance} (provenance `project:fixture:<name>`), and the unit counts per item.
