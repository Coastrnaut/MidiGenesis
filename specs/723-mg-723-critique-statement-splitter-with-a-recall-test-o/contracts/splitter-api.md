# Contract: critique splitter (MG-723)

```cpp
namespace mg::orch {
struct CritiqueSplitOptions { std::vector<std::string> extraSectionNames; };
std::vector<CritiqueStatement> splitCritique(const std::string& text, const CritiqueSplitOptions& = {});
std::string critiqueStatementsJson(const std::vector<CritiqueStatement>&);  // canonical, byte-stable
const std::vector<std::pair<std::string, std::string>>& critiqueMetricAliases();  // id -> alias (frozen copy)
}
```
- Pure: same input, same bytes. Never labels support (MG-741 consumes the statements).
- Consumers: MG-741 matcher, E48 analyses, later `critique check` command (R6-159).
