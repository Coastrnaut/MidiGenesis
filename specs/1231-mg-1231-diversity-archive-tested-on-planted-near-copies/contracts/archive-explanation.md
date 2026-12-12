# Contract: archive decisions and merge explanation (MG-1231)

`Result<ArchiveMergeReport> explainArchiveMerges(const RankingResult& r, double archiveMinDistance,
const std::vector<NamedComposition>& music, const std::map<std::string, std::string>& classOf, const ArchiveMergeOptions&)`

- One entry per candidate of `r.ranked`, rank order, decision from `r.archiveDecisions`.
- `merged`: music similarity = Jaccard of the invariant fingerprints of the candidate and the kept one when both
  compositions are given by id and both fingerprints are non-empty; else unknown.
  - similarity >= threshold: reason `near_copy`, text "near copy of <kept>: musical similarity s >= t; objective distance d < min".
  - otherwise or unknown: reason `objective_vector_close`, text "merged into <kept> only because their objective vectors
    are close (RMS distance d < archive minimum distance min); musical similarity s (below t: musically distinct)" or
    "musical similarity unknown".
- Classes: `classOf[id]` or `unlabelled`; kept/dropped(merged)/not considered (archive_full, all_unknown) per class.
- Errors: `originality.bad_options`. Disclaimer: `kSimilarityDisclaimer`.
- Unchanged: which candidates are archived, `rankingJson`, all MG-274 fields.
