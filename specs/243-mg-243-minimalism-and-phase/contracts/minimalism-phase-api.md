# Contract: `midigenesis/generators/minimalism_phase.h` (namespace `mg::gen::mph`)

```cpp
inline constexpr int kMinBars = 2, kMinSpan = 12, kMinSlots = 3, kMaxSteps = 8192, kAdditiveRepeats = 2;
int phaseOffset(int bar, int n);                          // floor(bar / 2) mod n
int phaseCycleBars(int n);                                // 2 n
std::vector<int> nextPermutation(std::vector<int> v);     // lexicographic successor, wraps to sorted
long long permutationCycleLength(const std::vector<int>& multiset);
std::vector<int> durationParts(int n, RandomStream& rng); // parts 1..3, sum n, contains 1 and 2, sorted
int accumulationLayers(int scalePositions);               // min(3, (P - 1) / 2 - 1)
Result<std::vector<Note>> minimalismPhaseStrategy(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerMinimalismPhaseStrategies(GeneratorRegistry& r);
```

Strategies (category `minimalism`, role Lead; no parameters; version 1): `mp_additive_process`,
`mp_subtractive_process`, `mp_phase_shift`, `mp_rhythmic_permutation`, `mp_register_accumulation`.

Errors: `minimalism.infeasible`, `minimalism.budget`, `minimalism.unknown_strategy`.
