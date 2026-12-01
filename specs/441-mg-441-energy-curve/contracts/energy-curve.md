# Contract: energy curve (Qt-free, `mg::arrange`)

```cpp
Result<EnergyCurve> buildEnergyCurve(const Composition& song);              // read-only
Status setEnergyTarget(Composition& song, std::size_t section, double value);  // changes only sections[section].energy
Result<EnergyGenerationRequest> requestEnergyGeneration(const Composition& song, std::size_t section);  // no mutation
```

- `setEnergyTarget` leaves `song` unchanged on any error. On success the only difference is `sections[section].energy`.
- The studio applies `setEnergyTarget` through `StudioDocument::apply`, which adds one undo step.
- Generation is fulfilled outside this feature and only from a request that the user explicitly made.
