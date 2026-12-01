# Contract: side-by-side roll (MG-499)

```cpp
namespace mg::roll {
Viewport syncViewport(const Viewport& source, const Viewport& target);
struct MappedSelection { std::vector<StableId> ids, withoutMatch; };
MappedSelection mapSelection(const std::vector<StableId>& selected, const Scene& otherSide);
inline constexpr const char* kReadOnlyCompareMessage = "...";
class ReadOnlyEditSink : public EditSink { Status submit(...) override; Status submitExpression(...) override; int refused() const; };
}
```

Qt panel `mg::gui::SideBySideRollPanel(ws::WorkspaceService&)`: `showCandidate(record)`, `showSongs(...)`,
`baseRoll()`, `candidateRoll()`, `baseSong()`, `candidateSong()`, `statusText()`, `selectionText()`, `refusedEdits()`,
`setConfirm(fn)`, `requestPromotion()`, signal `promotionRequested(QString recordHash)`. Object names:
`sideBySidePanel`, `sideBySideBaseLabel`, `sideBySideBaseRoll`, `sideBySideCandidateLabel`, `sideBySideCandidateRoll`,
`sideBySideSelection`, `sideBySidePromote`, `sideBySideStatus`.
