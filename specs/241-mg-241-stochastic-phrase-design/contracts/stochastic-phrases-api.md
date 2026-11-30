# Contract: `midigenesis/generators/stochastic_phrases.h` (namespace `mg::gen::sph`)

```cpp
inline constexpr int kMinBars = 2, kMinSpan = 12, kMaxSteps = 8192;
inline constexpr int kPersistNum = 3, kPersistDen = 4;
int sampleWeighted(const std::vector<int>& weights, RandomStream& rng);
struct SuccessorModel { int states; std::vector<std::vector<int>> next; };
SuccessorModel stepModel(int states);
std::vector<std::vector<bool>> backwardFeasible(const SuccessorModel& m, const std::vector<std::vector<bool>>& allowed,
                                                const std::vector<bool>& target);
Result<std::vector<int>> sampleConstrained(const SuccessorModel& m, const std::vector<std::vector<bool>>& allowed,
                                           const std::vector<bool>& target, int start, RandomStream& rng);  // stochastic.infeasible
const std::vector<std::vector<int>>& renewalDistributions();
std::vector<int> correlatedWalk(int states, int start, int dir, int steps, RandomStream& rng);
std::string sampleGrammar(char symbol, RandomStream& rng);  // 'S' or 'R'
const std::vector<int>& chordToneDurations();
const std::vector<int>& chordToneDurationWeights();
Result<std::vector<Note>> stochasticPhraseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerStochasticPhraseStrategies(GeneratorRegistry& r);
```

Strategies (category `stochastic`, role Lead; no parameters; version 1): `sp_constrained_first_order`,
`sp_renewal_rhythm`, `sp_correlated_walk`, `sp_weighted_grammar`, `sp_duration_conditioned`.

Errors: `stochastic.infeasible` (bars < 2, span < 12, infeasible constraints, grammar with P < 8),
`stochastic.budget` (> 8192 steps), `stochastic.unknown_strategy`.
