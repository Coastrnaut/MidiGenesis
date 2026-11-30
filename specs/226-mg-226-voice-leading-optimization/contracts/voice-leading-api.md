# Contract: `midigenesis/generators/voice_leading.h` (namespace `mg::gen::voicelead`)

```cpp
using Voicing = std::vector<int>;
Result<std::vector<Voicing>> enumerateVoicings(const std::vector<int>& pcs, int root, int voices, int low, int high, bool rootInBass);
int movement(const Voicing& a, const Voicing& b);   // sum |a_i - b_i|, equal sizes
int bottleneck(const Voicing& a, const Voicing& b); // max |a_i - b_i|
struct Objective {
    std::function<bool(std::size_t chord, const Voicing&)> nodeOk;
    std::function<double(std::size_t chord, const Voicing&)> nodePenalty;
    std::function<bool(std::size_t chord, const Voicing& prev, const Voicing& next)> edgeOk;  // chord = index of next
    std::function<double(std::size_t chord, const Voicing& prev, const Voicing& next)> edgePenalty;
};
double sequenceCost(const std::vector<Voicing>& seq, const Objective& o);   // nodes + movement + edge penalties
// Exact minimum-cost sequence; candidates[k] are chord k's voicings; first (if set) fixes chord 0; pins fix others.
Result<std::vector<Voicing>> optimise(const std::vector<std::vector<Voicing>>& candidates, const Objective& o,
                                      const std::optional<Voicing>& first, const std::map<std::size_t, Voicing>& pins = {});
void registerVoiceLeadingStrategies(GeneratorRegistry& r);
```

Errors: `voicelead.infeasible`, `voicelead.no_harmony`, `voicelead.too_large`, `voicelead.locked`.

Strategies (category `voice_leading`, roles Piano, Chords, Pad, Strings, version 1):

| id | parameters |
|---|---|
| `vl_shortest_path` | voices 3..5 (4) |
| `vl_assignment_motion` | voices 3..5 (4) |
| `vl_common_tone` | voices 3..5 (4) |
| `vl_contrary_outer` | voices 3..5 (4) |
| `vl_register_aware` | register 0.2..0.8 (0.3) |
| `vl_spacing_targets` | spacing 0..1 (0.7) |
