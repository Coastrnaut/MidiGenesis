# Contract: ranking API additions (MG-647, include/midigenesis/analysis/ranking.h)

Library contract of the Qt-free core; no CLI/MCP surface in this feature.

```cpp
inline constexpr const char* kSelectionSchemaVersion = "mg.selection.v1";
std::optional<double> policyValue(const std::optional<double>& v, UnknownPolicy p);   // the one unknown-policy point
std::string unknownPolicyRule(UnknownPolicy p);                                         // "exclude: ..." / "pessimistic: ..."
Result<UnknownPolicy> unknownPolicyFromName(const std::string& name);                   // incomparable | exclude | pessimistic
KendallTau kendallTauB(const std::vector<std::optional<double>>& x, const std::vector<std::optional<double>>& y);
enum class RankerKind { Pareto, Composite, Chebyshev, Sweep };
std::string rankerName(RankerKind k);
Result<RankerKind> rankerFromName(const std::string& name);                            // else ranking.bad_options
std::optional<double> chebyshevScore(const std::vector<std::optional<double>>& resolved, const std::vector<double>& weights);
std::vector<std::vector<double>> simplexWeightGrid(std::size_t m, std::size_t steps);
Result<SelectionReport> selectCandidates(const std::vector<RankCandidate>& c, const SelectionOptions& o);
std::string selectionJson(const SelectionReport& r, const SelectionOptions& o);
```

`RankingResult` gains `ConflictDiagnostic diagnostic`. `rankingJson` gains the additive `diagnostic` key (same shape as below); its other keys are unchanged.

Errors (existing codes only): `ranking.no_objectives`, `ranking.unknown_metric`, `ranking.bad_options` (unknown ranker or policy name, all-zero weights for chebyshev, sweep steps 0 or more than 10000 vectors, plus the existing option checks).

`selectionJson` shape:

```json
{"schema":"mg.selection.v1","ranker":"chebyshev","policy":"incomparable","rule":"exclude: ...",
 "objectives":[{"metric":"...","sense":"more","weight":1}],
 "diagnostic":{"candidates":3,"front_size":3,"missing_rate":0,
   "pairs":[{"a":0,"b":1,"metric_a":"...","metric_b":"...","n":3,"tau":-1,"conflicting":true,"reason":""}],
   "missingness":[{"metric":"...","known":3,"unknown":0,"rate":0}]},
 "sweep_vectors":0,
 "order":[{"id":"B","index":1,"rank":0,"front":0,"score":0.2,"resolved_objectives":2,"values":[0.6,0.6],"unknown":[],"sweep_wins":0,"sweep_mean_rank":0}]}
```
