# Contract: `midigenesis/generators/dynamical_systems.h` (namespace `mg::gen::dyn`)

```cpp
inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 12;      // high - low
inline constexpr int kMaxSteps = 8192;   // half-beat steps per run
struct V3 { double x, y, z; };
struct V2 { double x, y; };
int quantise(double v, double lo, double hi, int levels);
std::vector<V3> rosslerSamples(V3 init, int count);   // after the fixed transient, every 10th RK4 step
std::vector<V3> thomasSamples(V3 init, int count);
V3 rosslerDerivative(V3 s); V3 thomasDerivative(V3 s);
std::vector<V2> ikedaOrbit(V2 init, int count);       // after 100 transient iterates
V2 ikedaStep(V2 s);
std::vector<int> tentOrbit(int q, int p0, int count);  // exact; first element p0
std::vector<double> circleLift(double theta0, double omega, double k, int count);  // count + 1 values
std::vector<V2> standardOrbit(V2 init, double k, int count);  // (theta, p), first element init
V2 standardStep(V2 s, double k);
V3 rosslerInit(int i); V3 thomasInit(int i); V2 ikedaInit(int i); V2 standardInit(int i);  // i in 0..15
const std::vector<int>& tentDenominators(); const std::vector<double>& circleOmegas(); const std::vector<double>& standardKs();
Result<std::vector<Note>> dynamicalStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerDynamicalSystemStrategies(GeneratorRegistry& r);
```

Strategies (category `chaos`, role Lead; no parameters; version 1): `ds_rossler_spikes`, `ds_thomas_rotation`,
`ds_ikeda_dynamics`, `ds_tent_rational_rhythm`, `ds_circle_map_lock`, `ds_standard_map_two_voice`.

Errors: `dynamical.infeasible` (bars < 2, high - low < 12), `dynamical.budget` (steps > 8192),
`dynamical.diverged` (non-finite state), `dynamical.unknown_strategy`.
