# Contract: `midigenesis/generators/spectral_mappings.h` (namespace `mg::gen::sac`)

```cpp
inline constexpr int kMinBars = 2, kMinSpan = 12, kMaxSteps = 8192, kMaxPartial = 64;
inline constexpr double kToleranceCents = 30.0;
double noteFrequency(double note);                       // 440 * 2^((note - 69) / 12)
struct Quantized { int note; double cents; };
Quantized quantize(double hz);                           // nearest note, halves up
double partialFrequency(double f0, int n, double B);     // n f0 sqrt(1 + B n^2)
struct Partial { int n; double hz; int note; double cents; };
std::vector<Partial> admissiblePartials(double f0, double B, int low, int high);
int virtualFundamental(int rootPc, int low);             // -1 when none
double modeShape(int n, double x);                       // sin(n pi x)
double beatFrequency(double f1, double f2);              // |f1 - f2|
const std::vector<double>& stiffnessFixture();
const std::vector<std::pair<int, int>>& periodPairs();
const std::vector<int>& detuningCents();
const std::vector<double>& initialPhases();
Result<std::vector<Note>> spectralMappingStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerSpectralMappingStrategies(GeneratorRegistry& r);
```

Strategies (category `spectral`, role Lead; no parameters; version 1): `sa_partial_ranking`,
`sa_inharmonic_partials`, `sa_modal_contour`, `sa_interference_rhythm`, `sa_beat_accents`.

Errors: `spectral.infeasible`, `spectral.budget`, `spectral.unknown_strategy`.
