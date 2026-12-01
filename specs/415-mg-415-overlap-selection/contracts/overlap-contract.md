# Contract: overlap selection (MG-415)

```cpp
struct PickEntry { StableId noteId; StableId trackId; std::string text; };
struct GestureResult { enum class Kind { None, SelectionChanged, Edit, Refused, Ambiguous }; ...; std::vector<PickEntry> picks; };
std::string pitchName(int pitch);                 // "C4" for 60, "C#4" for 61, "C-1" for 0, "G9" for 127
std::string describeCandidate(const NoteItem& n); // PickEntry text

class RollGesture {
    bool picking() const;
    const std::vector<PickEntry>& pickList() const;
    std::size_t pickIndex() const;
    void cyclePick(int step);                             // wraps
    void pickFirst(); void pickLast();
    GestureResult acceptPick(const Scene& scene);         // SelectionChanged; Refused pianoroll.pick_stale / no_pick
    GestureResult pickNote(const Scene& scene, StableId noteId);
    void cancelPick();
};
```

Press rule: candidates = editable hit candidates whose track is in the scope, front first. If >= 2 and none selected:
open the list (index 0), return Ambiguous, leave press state Idle (move/release do nothing). If a pick list is open and
the press is at the same pixel: cycle by +1 and return Ambiguous again. Selected candidate present: use it.

Widget: child `QListWidget` objectName `overlapPickList`, accessible name "Overlapping notes"; keys Down/Up/Tab/
Shift+Tab cycle, Home/End, Enter/Return accept, Escape cancel; item click accepts; focus returns to the roll on close.
