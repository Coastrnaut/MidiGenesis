# Contract: MG-2787 rules

```cpp
namespace mg::roll {
struct CanvasTextRow { std::string text; int x = 0, y = 0; Rgba ink{}, under{}; double ratio = 0; };
std::vector<CanvasTextRow> canvasTextContrast(const DrawList& list);   // one row per text, paint order
inline constexpr double kCanvasTextMinContrast = 4.5;
}
namespace mg::shell {
struct TabStop { int x = 0, y = 0; };
int readingOrderUpMoves(const std::vector<TabStop>& cycle, int tolerance = 24);  // cyclic; > 1 is a finding
struct UiaElement { std::string path, role, name, help; bool visible = true; int x = 0, y = 0, w = 0, h = 0;
                    int parent = -1; bool clipsChildren = false; };
struct A11yFinding { std::string rule, path, detail; };
std::vector<A11yFinding> uiaRuleFindings(const std::vector<UiaElement>& tree);
}
```

Tests: backlog.r8_514.ac01(_planted) core; backlog.r8_514.ac02/ac03/ac04(_planted) mg_studio_tests
test_accessibility_gate_ext slots.
