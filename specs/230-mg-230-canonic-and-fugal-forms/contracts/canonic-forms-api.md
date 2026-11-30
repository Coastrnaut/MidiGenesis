# Contract: `midigenesis/generators/canonic_forms.h` (namespace `mg::gen::canonic`)

```cpp
struct VoiceNote { Tick start; Tick duration; int pitch; };
struct CanonicScore { std::vector<std::vector<VoiceNote>> voices; };
Result<CanonicScore> canonicVoices(const std::string& id, const StrategyInput& in, RandomStream& rng);  // strategy's stream
void registerCanonicFormStrategies(GeneratorRegistry& r);
```

Constants: `kMinRegister` 24, `kMinBars` 4, `kMaxAmbitus` 16, `kSearchBound` 20000, `kAttempts` 48.

Errors: `canon.infeasible`, `canon.unknown_strategy`.

Strategies (category `canon`, roles Piano, Strings; no parameters; version 1): `cnf_delayed_canon`,
`cnf_interval_canon`, `cnf_diminution_canon`, `cnf_augmentation_canon`, `cnf_stretto`, `cnf_fugal_exposition`.
