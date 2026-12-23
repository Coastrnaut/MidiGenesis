# Contract: register blend diagnosis (MG-2396)

```cpp
namespace mg::orch {
inline constexpr const char* kRegisterBlendSchema = "mg.register_blend_diagnosis/1";
struct BlendDeclaration { std::string trackA, trackB; std::optional<int> firstBar, lastBar; };
Result<std::vector<BlendDeclaration>> blendDeclarationsFromJson(const Json& list);          // orch.blend.malformed|bars
Result<Json> registerBlendDiagnosis(const Composition& song, const std::vector<BlendDeclaration>& blends); // orch.blend.track|pair|bars
}
```

Findings ordered by bar, then track a index, then track b index. Text lines:
- `bar <n>: <a> and <b> collide in register (<k> notes)`
- `bar <n>: <a> and <b> blend in register on purpose (<k> notes, declaration <i>)`

With no declarations: every finding is `collision`, `involved_notes` equals the metric's involved count. Read only.
