# Contract: orchestrator texture style (MG-2374)

```cpp
namespace mg::orch {
inline constexpr const char* kVoicedPairTexture = "voiced_pair";
struct OrcRequest { /* existing fields */ std::string texture; };  // "" = old route
bool isVoicedPair(const std::vector<Note>& part);
}
```

`proposeOrchestration` with `texture == "voiced_pair"`:
- refuses an unknown style and an instrument with maxPolyphony < 2 (`orch.orc.bad_request`);
- drops a dry-run candidate that is not a voiced pair: `<strategy> seed <n>: not a voiced pair (texture voiced_pair)`;
- attempts max(4 x candidates, 2 x strategies);
- `orch.orc.infeasible` when nothing is kept.
