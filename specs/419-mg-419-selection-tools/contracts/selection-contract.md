# Contract: MG-419 selection tools

```cpp
namespace mg::roll {
enum class SelectMode : std::uint8_t { Replace, Add, Toggle };
std::vector<NoteTarget> notesInRect(const Scene&, const EditScope&, const Viewport&, const PixelRect& r);
std::vector<NoteTarget> notesStartingIn(const Scene&, const EditScope&, TickRange r);
std::vector<NoteTarget> combineSelection(const std::vector<NoteTarget>& current, const std::vector<NoteTarget>& picked, SelectMode);
std::vector<NoteTarget> scopeOrder(const Scene&, const EditScope&);  // editable, (start, pitch, ID)
enum class CursorStep : std::uint8_t { Next, Prev, Up, Down };
StableId stepCursor(const Scene&, const EditScope&, StableId cursor, CursorStep);  // 0 when none
struct IdRejection { StableId id; std::string reason; };
struct IdSelection { std::vector<NoteTarget> selected; std::vector<IdRejection> rejected; };
IdSelection resolveIds(const Scene&, const EditScope&, const std::vector<StableId>& ids);
struct SelectionSummary { std::size_t notes = 0, tracks = 0; std::string text; };
SelectionSummary selectionSummary(const std::vector<NoteTarget>& sel);
}
// RollGesture additions: setSelectModifiers(bool shift, bool alt); marqueeActive(); marqueeRect(); marqueeIsRange();
// stepCursor(scene, CursorStep, bool extend); toggleCursor(scene); extendCursorTo(scene, bool first);
// clearSelection(); selectIds(scene, ids, SelectMode) -> IdSelection; cursor().
// mg::tl::SharedSelection additions: notes(), setNotes(std::vector<StableId>), clearNotes().
// LayeredRollEditor::setSharedSelection(mg::tl::SharedSelection*); LayeredRollWidget::selectionText().
```
