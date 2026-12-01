# Contract: MG-425 scale and chord guides

```cpp
namespace mg::roll {
struct GuideSettings { bool scale = true; bool chord = true; bool any() const; };
enum class GuideKind : std::uint8_t { Scale, Chord };
struct GuideRegion { GuideKind kind; Tick start, end; std::vector<int> pitchClasses; int emphasis; std::string label; bool known; };
std::vector<GuideRegion> harmonyRegions(const Composition& song);
// Guide batches (Background layer, after the rows) and labels (Label layer) inserted into a copy of `base`.
DrawList withGuides(const DrawList& base, const std::vector<GuideRegion>& regions, const GuideSettings& settings,
                    const Viewport& vp, const RenderTheme& theme);
std::string describeGuides(const std::vector<GuideRegion>& regions, const GuideSettings& settings, Tick at);
}
```

Widget: `LayeredRollWidget::setGuideSettings`, `guideSettings()`; keys K (scale) and J (chord); accessible text.
