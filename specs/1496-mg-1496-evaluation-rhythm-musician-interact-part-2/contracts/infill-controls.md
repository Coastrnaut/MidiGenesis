# Contract: infill controls (MG-1496)

```text
struct InfillControls {
    std::optional<int> low, high;      // pitch range, pitched parts only
    std::optional<int> polyphony;      // max sounding notes at a new note's start
    std::vector<int> density;          // max new notes starting per bar (one value, or one per regenerated bar)
    std::optional<double> busyness;    // max share of a bar's sixteenth positions with new onsets
};
RegenSpec::controls : std::optional<InfillControls>
```

- Refusal `regen.bad_controls` (song unchanged) for any invalid value listed in the spec's edge cases.
- Order: range, busyness, density, polyphony; then locks/protection and the collision rule as before.
- Report: the five counters; the log lines and every other field keep their meaning.
