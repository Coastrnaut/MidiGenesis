# Contract: `midigenesis/generators/expression_generation.h` (namespace `mg::gen::ex`)

```cpp
inline constexpr int kMinSpan = 12, kMaxSteps = 8192;
Result<std::vector<Note>> baseLine(const StrategyInput& in, RandomStream& rng);   // expr.infeasible / expr.budget
double ritardandoMap(double x);                     // x / 2 + x^2 / 2
double rubatoMap(double x, double r);               // piecewise linear, w(1/2) = (1 + r) / 2
int metricWeight(const Context& ctx, Tick t);       // 3 / 2 / 1 / 0
Result<std::vector<Note>> expressionStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerExpressionStrategies(GeneratorRegistry& r);
```

Strategies (category `expression`, role Lead; no parameters; version 1): `ex_phrase_crescendo`,
`ex_cadence_ritardando`, `ex_articulation_contrast`, `ex_accent_shaping`, `ex_rubato_compensation`,
`ex_ensemble_timing`.

Errors: `expr.infeasible`, `expr.budget`, `expr.unknown_strategy`.
