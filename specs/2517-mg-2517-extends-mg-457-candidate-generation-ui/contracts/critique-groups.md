# Contract: critique fact groups (MG-2517)

```cpp
namespace mg::orch {
struct CritiqueFactGroup {
    std::string metric, kind, track;
    int bar = 1, bars = 1;
    std::vector<int> rounds;
    int kept = 0;
    std::vector<std::string> candidates;
    std::string label;
};
// Rounds of one loop grouped by their cited fact, in the order of each group's first round. Pure; reads only.
std::vector<CritiqueFactGroup> groupCritiqueRounds(const std::vector<CritiqueRoundRecord>& rounds);
}
```

Tests: `backlog.r8_244.ac01` (`critique_groups_check ac01`), `backlog.r8_244.ac01_planted` (`ac01-planted`).
