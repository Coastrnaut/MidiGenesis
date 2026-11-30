# Contract: `midigenesis/generators/algorithmic_form.h` (namespace `mg::gen::af`)

```cpp
inline constexpr int kMinBars = 5, kMinSpan = 12, kMinPositions = 8, kMaxSteps = 8192;
struct Event { int slot; int len; int rank; };
using Line = std::vector<Event>;
int bandBase(int scalePositions);                 // max(0, (P - 8) / 2)
Line transpose(const Line& l, int k);
Line invert(const Line& l, int b0);
Line retrograde(const Line& l);
Line ornament(const Line& l);
Line firstHalfTwice(const Line& l, int n);
Line divide(const Line& l, int level);
std::string formPlan(const std::string& id, int bars);
Result<std::vector<Note>> algorithmicFormStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerAlgorithmicFormStrategies(GeneratorRegistry& r);
```

Strategies (category `form`, version 1, no parameters): `af_rondo`, `af_variation_set`, `af_arch`, `af_sonata`,
`af_passacaglia` (role Lead) and `af_ground_bass` (role Bass).

Errors: `form.infeasible`, `form.budget`, `form.unknown_strategy`.
