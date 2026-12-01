# Contract: MG-531 accessible arrangement

## Qt-free (`midigenesis/arrange/accessible_arrangement.h`)

```cpp
namespace mg::arrange {
struct KeyEquivalent { std::string id, pointer, keys, endState; };
const std::vector<KeyEquivalent>& timelineKeyEquivalents();
std::string cellStatusText(const Composition& song, const tl::Timeline& tl, StableId track, std::size_t section,
                           const AgentOverlay* overlay);  // section: index into song.sections or tl::kNoSection
std::string arrangementListing(const Composition& song, const tl::Timeline& tl, const AgentOverlay* overlay);
int keyboardStartBar(const tl::Timeline& tl, std::optional<std::size_t> section, int firstVisibleBar);
}
```

Unknown track id: "<id>: not a track of this song". Pure, deterministic, no I/O.

## Timeline view keys (focus in `arrangementTimelineView`)

| Keys | Equals pointer action |
|---|---|
| Left / Right, then Enter or Space | click on a section marker |
| Up / Down | click on a lane header |
| Ctrl+Up / Ctrl+Down | Ctrl+click on a lane header |
| Ctrl+Left / Ctrl+Right | click on a bar of the active lane |
| Shift+Left / Shift+Right | Shift+click on a bar |
| Home, End, PageUp, PageDown | click on the overview strip; wheel |
| + / - | Ctrl+wheel |
| F / Shift+F | (no pointer equivalent beyond the overview; kept) |
| Esc | (clears the range) |
| Ctrl+L | (listing; no pointer equivalent needed) |
| status text (spoken description) | marker tooltip |

`ArrangementTimelineView::setAgentOverlay(const arrange::AgentOverlay*)`; `listingText()`; `keyEquivalents()`.

## Agent overlay panel
`arrangementListing()`; cell `Qt::AccessibleTextRole` = `cellStatusText`; keyboard current-cell change lists the same ids as `selectCell`.
