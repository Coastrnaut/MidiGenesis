# Contract: explicit multi-track editing (MG-414)

Core additions (`include/midigenesis/pianoroll/edit.h`):

```cpp
EditScope multiTrackScope(const Composition& song, const LayerOrder& order, const std::vector<StableId>& chosen);
std::string describeScope(const Composition& song, const EditScope& scope);
std::string describeEdit(const Composition& song, const NoteEdit& edit);
// MultiTrack mode and edit.trackCount() > 1 and confirmedToken != scope.token() -> pianoroll.scope_unconfirmed.
Status checkBulkConfirmation(const NoteEdit& edit, const EditScope& scope, std::string_view confirmedToken);
```

Core additions (`include/midigenesis/pianoroll/gesture.h`, `RollGesture`):

```cpp
GestureResult selectAll(const Scene& scene);                 // every unlocked note of scope tracks
GestureResult nudge(const Scene& scene, Tick dt, int dp);    // one Move edit of the selection, clamped; None if no-op
GestureResult changeVelocity(const Scene& scene, int dv);    // one Velocity edit, clamped to 1..127; None if no-op
```

Qt:

- `LayeredRollEditor`: `setFocusMode()`, `setMultiTrack(std::vector<StableId> chosen)`, `chosenTracks()`,
  `confirmScope()`, `confirmedToken()`, `scopeDescription()`; `submit` = current scope -> checkBulkConfirmation ->
  validateEdit -> StudioDocument::apply(label = describeEdit).
- `LayeredRollWidget`: `setScopeDescription(QString)` (banner + accessible description), keys as in data-model;
  signals `scopeConfirmationRequested()` (Enter) and `scopeConfirmationRequired(QString description)`.
