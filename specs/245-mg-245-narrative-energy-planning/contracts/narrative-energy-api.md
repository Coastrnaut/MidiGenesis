# Contract: `midigenesis/generators/narrative_energy.h` (namespace `mg::gen::ne`)

```cpp
inline constexpr int kMinBars = 4, kMinSpan = 12, kMaxSteps = 8192;
struct Target { double density; double dynamics; double reg; double energy() const; };
Result<std::vector<Target>> targetCurve(const std::string& id, int bars, RandomStream& rng);  // energy.unknown_strategy
double barPosition(int b, int bars);                                   // (b + 1/2) / bars
double piecewiseLinear(const std::vector<double>& xs, const std::vector<double>& ys, double x);
int onsetsFor(double t, int n);                                        // clamp(round(t n), 1, n)
int velocityFor(double t);                                             // 40 + round(80 t)
int highestRankFor(double t, int positions);                           // round(t (P - 1))
double realisationBound(int n, int positions);
Result<std::vector<Note>> narrativeEnergyStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerNarrativeEnergyStrategies(GeneratorRegistry& r);
```

Strategies (category `energy`, role Lead; no parameters; version 1): `ne_piecewise_target`, `ne_density_staging`,
`ne_delayed_climax`, `ne_multiple_climaxes`, `ne_controlled_release`.

Errors: `energy.infeasible`, `energy.budget`, `energy.unknown_strategy`.
