# Contract: `midigenesis/generators/bass_interaction.h` (namespace `mg::gen::bassint`)

```cpp
inline constexpr int kMinBars = 2;
inline constexpr int kMinSpan = 15;  // high - low
std::vector<Note> guideLead(const StrategyInput& in);                       // FR-003 reference lead
Result<std::vector<Note>> contraryBass(const std::vector<Note>& lead, const StrategyInput& in, RandomStream& rng);
Result<std::vector<Note>> bassInteraction(const std::string& id, const StrategyInput& in, RandomStream& rng);
void registerBassInteractionStrategies(GeneratorRegistry& r);
```

Strategies (category `bass`, role Bass, no parameters, version 1): `bi_contrary_to_lead`,
`bi_syncopated_anticipation`, `bi_chromatic_walk`, `bi_delayed_root`, `bi_pedal_to_walking`, `bi_call_response`.

Errors: `bass_interaction.infeasible` (bars < 2, high - low < 15, empty/unsorted/overlapping lead or no lead onset
in the span), `bass_interaction.unknown_strategy`.
