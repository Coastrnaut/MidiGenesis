# Contract: focus-mode editing (MG-413)

## Core (`include/midigenesis/pianoroll/edit.h`, mg_core)

```cpp
enum class EditMode : std::uint8_t { Focus, MultiTrack };
struct ScopeExclusion { StableId trackId; std::string reason; };
struct EditScope { EditMode mode; std::vector<StableId> tracks; std::vector<ScopeExclusion> excluded;
                   bool contains(StableId) const; bool empty() const; std::string token() const; };
EditScope focusScope(const Composition& song, const LayerOrder& order);
enum class EditKind : std::uint8_t { Move, Resize, Delete, Velocity };
struct NoteTarget { StableId noteId; StableId trackId; };
struct NoteEdit { EditKind kind; std::vector<NoteTarget> targets; Tick deltaTick; int deltaPitch; Tick deltaDuration;
                  int deltaVelocity; std::string scopeToken; std::size_t trackCount() const; std::string label() const; };
Status validateEdit(const Composition&, const NoteEdit&, const EditScope&);
Status applyEdit(Composition&, const NoteEdit&, const EditScope&);   // all-or-nothing; only target notes change
class EditSink { public: virtual ~EditSink(); virtual Status submit(const NoteEdit&, const EditScope&) = 0; };
```

## Core (`include/midigenesis/pianoroll/gesture.h`, mg_core)

```cpp
struct GestureResult { enum class Kind : std::uint8_t { None, SelectionChanged, Edit, Refused };
                       Kind kind; NoteEdit edit; std::string code; std::string message; };
struct DragPreview { bool active; EditKind kind; Tick deltaTick; int deltaPitch; Tick deltaDuration; std::vector<StableId> notes; };
class RollGesture {
public:
    static constexpr int kDragThresholdPx = 3;
    void setScope(EditScope scope);                         // drops selection outside the scope
    const EditScope& scope() const;
    const std::vector<NoteTarget>& selection() const;
    void syncSelection(const Scene& scene);                 // drop missing/moved/out-of-scope notes
    GestureResult press(const Scene&, const LayerOrder&, const Viewport&, std::int64_t x, std::int64_t y, bool additive);
    void move(const Scene&, const Viewport&, std::int64_t x, std::int64_t y);   // preview only
    GestureResult release(const Scene&, const Viewport&, std::int64_t x, std::int64_t y);
    void cancel();
    GestureResult deleteSelection();
    const DragPreview& preview() const;
    bool dragging() const;
};
std::vector<PixelRect> previewRects(const Scene&, const Viewport&, const DragPreview&);
```

## Qt (`src/gui`)

- `LayeredRollWidget`: `setEditSink(EditSink*)`, `gesture()`, focus policy StrongFocus; mouse press/move/release and
  Delete/Escape keys forward to `RollGesture`; signal `editRefused(QString code, QString message)`; paints selection
  (Selection layer) and preview (Overlay layer, dashed).
- `LayeredRollEditor(StudioDocument*, LayeredRollWidget*)`: owns `TrackLayerModel`; `setActiveTrack(id)`;
  `currentScope()`; implements `EditSink::submit` = recompute scope, `validateEdit`, `StudioDocument::apply(label)`.
  Seam: MG-327 replaces the document with the workspace service behind `EditSink`.
