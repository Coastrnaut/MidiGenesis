# Contract: mg::validity (MG-287)

```cpp
namespace mg::validity {
std::optional<double> spearman(const std::vector<double>& x, const std::vector<double>& y);   // nullopt: n < 3 or constant
std::optional<double> kendallTauB(const std::vector<double>& x, const std::vector<double>& y);
Correlation correlate(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y,
                      int resamples, std::uint64_t seed, int permutations);
enum class Level { Interval, Ordinal };
std::optional<double> krippendorffAlpha(const std::vector<std::vector<std::optional<double>>>& raterByUnit, Level level);
const std::vector<std::string>& studiedMetrics();
Result<HumanValidity> metricHumanValidity(const study::RatingData&, const MetricTable&, const HumanValidityConfig&);
std::vector<InvarianceRow> invarianceChecks(const std::vector<analysis::CalibrationReference>&);
std::vector<KnownGroupsRow> knownGroups(const std::vector<analysis::CalibrationReference>&, std::uint64_t seed);
Composition degrade(const Composition&, std::uint64_t seed);   // seeded pitch shuffle per pitched non-drum track
std::vector<GamingRow> gamingProbe(const std::vector<analysis::CalibrationReference>&, int budget, std::uint64_t seed);
std::vector<RankStabilityRow> rankStability(const Json& benchmarkReport, int resamples, std::uint64_t seed);
Result<ValidityReport> runValidityStudy(const ValidityConfig&, const Json* benchmarkReport);
Json reportToJson(const ValidityReport&);
}
```

Rank stability: the seed agreement is Kendall's tau-a over arm pairs of the per-seed arm means (sign agreement,
ties counted as 0, divided by the number of arm pairs); tau-b is not used there because it is undefined for two
arms. Report field `mean_seed_rank_agreement`.

Errors: `validity.bad_input`, `validity.bad_data`. Tool: `validity_tool run REPO [--out F]`, `check REPO`,
`stats spearman|kendall X... -- Y...`, `stats alpha-interval|alpha-ordinal JSON_MATRIX`.
