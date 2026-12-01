# Contract: MG-421 move and resize

```cpp
namespace mg::roll {
enum class HitPart : std::uint8_t { None, Body, ResizeEnd, ResizeStart };
inline constexpr int kStartHandleMinWidthPx = 8;  // static_assert(kStartHandleMinWidthPx == 2 * kResizeHandlePx)

enum class EditKind : std::uint8_t { Move, Resize, Delete, Velocity, Timing, Create, ResizeStart };
// ResizeStart: start += deltaTick, duration -= deltaTick (end fixed). Label "Resize start of N notes[ in M tracks]".
// Resize / ResizeStart leaving a length < 1: pianoroll.edit_nonpositive_length (song unchanged).

enum class Axis : std::uint8_t { None, Time, Pitch };
struct DragPreview { /* existing fields */ Axis axis = Axis::None; };

class RollGesture {
public:
    void setConstrain(bool held);           // Shift during a move drag
    bool constrained() const;
    bool cancel();                          // restores the pre-press selection; true when the selection changed
    enum class Edge : std::uint8_t { Start, End };
    GestureResult resizeEdge(const Scene& scene, Edge edge, int steps);  // keyboard; one edit or refusal
};
std::string describePreview(const DragPreview& p);  // status / accessible text during a drag
}
```

Widget: Shift during a drag constrains; hover over a handle shows a horizontal resize cursor and a status hint;
Alt+Shift+Left/Right = end edge, Alt+Ctrl+Left/Right = start edge; Escape and focus loss cancel and restore the
selection. Edits: `EditSink::submit` only (StudioDocument::apply, one undo step; one workspace version in workspace
mode).
