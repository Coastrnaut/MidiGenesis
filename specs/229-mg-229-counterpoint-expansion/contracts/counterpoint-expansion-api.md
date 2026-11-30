# Contract: `midigenesis/generators/counterpoint_expansion.h` (namespace `mg::gen::cpx`)

```cpp
struct VoiceNote { Tick start; Tick duration; int pitch; };
struct TwoVoices { std::vector<VoiceNote> lower, upper; };
Result<TwoVoices> counterpointVoices(const std::string& id, const StrategyInput& in, RandomStream& rng);  // strategy's stream
void registerCounterpointExpansionStrategies(GeneratorRegistry& r);
```

Constants: `kMinRegister` 24, `kMaxAmbitus` 16, `kMaxVertical` 19, `kMaxSimilarRun` 3, `kSearchBound` 300000, `kAttempts` 16.

Errors: `counterpoint.infeasible`, `counterpoint.unknown_strategy`.

Strategies (category `counterpoint`, roles Strings, Piano; no parameters; version 1): `cpx_second_species`,
`cpx_third_species`, `cpx_fourth_species`, `cpx_florid`, `cpx_invertible_octave`, `cpx_contrary_motion`,
`cpx_rhythmic_imitation`.
