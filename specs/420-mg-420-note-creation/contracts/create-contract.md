# Contract: MG-420 note creation

```cpp
namespace mg::roll {
enum class EditKind : std::uint8_t { Move, Resize, Delete, Velocity, Timing, Create };
struct NewNote { StableId trackId; Tick start; Tick duration; int pitch; int velocity; };
// NoteEdit::creations (Create only; targets empty). validateEdit/applyEdit errors for Create:
// pianoroll.edit_empty, pianoroll.edit_too_large, pianoroll.scope_changed, pianoroll.track_missing,
// pianoroll.out_of_scope, pianoroll.track_locked, pianoroll.create_out_of_range.

enum class RollTool : std::uint8_t { Select, Draw };
struct DrawPreview { bool active; StableId trackId; Tick start, duration, minDuration; int pitch, velocity; };
// RollGesture: setTool(RollTool), tool(), setActiveTrack(StableId), activeTrack(), defaultVelocity(),
// setDefaultVelocity(int), drawPreview(), createAtCursor(const Scene&) (Ctrl+Enter).
}
```

Widget: B toggles the draw tool; Ctrl+Enter adds at the cursor; the preview is drawn while drawing; Escape and focus
loss cancel. LayeredRollEditor keeps the widget's active track in sync with the layer model.
