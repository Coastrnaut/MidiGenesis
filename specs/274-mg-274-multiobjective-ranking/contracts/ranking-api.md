# Contract: `midigenesis/analysis/ranking.h`

```cpp
std::optional<double> objectiveValue(const Objective& o, const MetricValue* v);  // nullptr or unknown -> nullopt
bool objectiveDominates(const std::vector<std::optional<double>>& a, const std::vector<std::optional<double>>& b, UnknownPolicy p);
Result<RankingResult> rankCandidates(const std::vector<RankCandidate>& candidates, const RankingOptions& o);
std::vector<Objective> objectivesFromCalibration(const CalibrationProfile& p, const std::string& style, const std::vector<std::string>& metricIds);
std::vector<RankCandidate> syntheticRankingCandidates(std::size_t n = 240, std::uint64_t seed = 274);  // oracle fixture
std::vector<Objective> syntheticRankingObjectives();  // three More objectives used by the oracle
std::string rankingJson(const RankingResult& r, const RankingOptions& o);  // objectives exported with the result
std::string unknownPolicyName(UnknownPolicy p);   // "incomparable", "pessimistic"
std::string senseName(ObjectiveSense s);          // "more", "less", "target"
```

- Pure, deterministic; inputs never modified.
- `objectivesFromCalibration` returns Target objectives for sufficient targets of the style (insufficient or
  missing ones are skipped).
- `metric_tool rank-synthetic` prints `{"policies":[{"policy", "candidates":[{"id","values":[v|null,...],"front"}],
  "fronts":[[...]]}, ...]}` for both policies over `syntheticRankingCandidates()` with three More objectives on the
  synthetic metric ids `pitch.range_semitones`, `rhythm.syncopation`, `texture.polyphony_mean`.
