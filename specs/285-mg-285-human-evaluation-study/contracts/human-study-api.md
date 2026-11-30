# Contract: mg::stats and mg::study (MG-285)

```cpp
namespace mg::stats {
SignedRank wilcoxonSignedRank(const std::vector<double>& diffs);   // zeros dropped, mid-ranks, exact <= 300
double rankBiserial(const SignedRank& s);                           // 0 when no non-zero pairs
std::vector<HolmResult> holm(const std::vector<FamilyCell>& cells, double alpha);
BootstrapInterval bootstrapRankBiserial(const std::vector<double>& diffs, int resamples, std::uint64_t seed, double level = 0.95);
double quantile7(std::vector<double> v, double p);
}
namespace mg::study {
const std::vector<StudyScale>& studyScales();          // R1,R2,X1..X5,U1..U5
std::string extendedFormCsv(const blind::StudyPackage&, const std::string& rater);
Result<StudyResponses> parseExtendedForm(const blind::StudyPackage&, const std::string& rater, const std::string& csv);
Result<RatingData> ratingData(const blind::StudyPackage&, const std::vector<StudyResponses>&);   // locked only
Result<RatingData> ratingDataFromJson(const Json&); Json ratingDataToJson(const RatingData&);
Result<StudyReport> analyze(const RatingData&, const AnalysisPlan&);  Json reportToJson(const StudyReport&);
RatingData synthesize(const SyntheticSpec&);            // provenance synthetic-test, always
PowerResult simulatePower(const PowerAssumptions&);
}
```

Errors: `study.bad_form`, `study.no_consent`, `study.not_locked`, `study.duplicate_rater`, `study.bad_data`,
`study.bad_plan`.

Tool: `study_tool analyze RATINGS.json [OUT.json]`, `study_tool power [--raters N --pairs N --shift X ...]`,
`study_tool synthetic-demo`, `study_tool signed-rank d1 d2 ...` (prints W+, W-, n, p, r).
