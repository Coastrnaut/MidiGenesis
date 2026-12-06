# Contract: critique fact matcher (MG-741)

```cpp
namespace mg::orch {
struct CritiqueFact { std::string id, kind, metric, section, direction; double value = 0, median = 0; };
struct CritiqueSection { std::string id, name; int startBar = 0, endBar = 0; };
struct CritiqueFactSet { std::vector<CritiqueFact> facts, postFacts; std::vector<CritiqueSection> sections; };
struct CritiqueMatch { std::size_t statement = 0; std::string label, reason, factId, locator;
                       std::optional<double> stated, measured; };
std::vector<CritiqueMatch> matchCritique(const std::vector<CritiqueStatement>&, const CritiqueFactSet&);
std::string critiqueMatchesJson(const std::vector<CritiqueMatch>&);   // canonical, byte-stable
CritiqueFactSet critiqueFactSetFromJson(const mg::json::Value& song); // MG-701 facts.json song entry
}
```
- Pure, offline, Qt-free. Never contacts a provider; never guesses an alias.
- Consumers: E48 analyses, later `critique check` command (R6-159).

## Test program `r6_critique_match_check`
`r6_critique_match_check --root <repo> --out <dir> [--write]`; prints `r6_critique_match: OK` or the failures; exit 1
on failure. Registered as `core.r6_critique_match`.
