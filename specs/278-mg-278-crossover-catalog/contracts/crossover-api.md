# Contract: crossover catalog API (mg_core, Qt-free)

```cpp
namespace mg::evo {
std::string crossoverKindName(CrossoverKind k);
Result<CrossoverKind> crossoverKindFromName(const std::string& name);   // crossover.unknown_kind
Result<CrossoverChild> crossoverWithProvenance(const Composition& a, const std::string& idA,
                                               const Composition& b, const std::string& idB,
                                               CrossoverKind kind, RandomStream& rng, const CrossoverOptions& opt = {});
}
```

Guarantees: deterministic; on success the child validates without errors, keeps A's title, time map, key,
key changes, sections and A's locked material; every note and chord has exactly one origin; metadata
`lineage` = `crossover.<kind>(<idA>,<idB>)`, `crossover.spans` = one line per span.
