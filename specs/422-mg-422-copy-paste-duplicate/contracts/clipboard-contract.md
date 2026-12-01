# Contract: MG-422 copy, paste, duplicate

```cpp
namespace mg::roll {
struct ClipNote { StableId sourceTrack; Tick offset; Tick duration; int pitch; int velocity; Articulation articulation; };
struct NoteClipboard {
    std::vector<ClipNote> notes; Tick inBarOffset; int firstBar, lastBar; std::vector<StableId> sourceTracks;
    bool empty() const; std::string describe() const;  // "5 notes from 2 tracks, bars 3-4" (1-based bars)
};
Result<NoteClipboard> copyNotes(const Composition& song, const std::vector<NoteTarget>& selection);
enum class MappingMode : std::uint8_t { SameTracks, ActiveTrack, Explicit };
struct TrackMapping {
    MappingMode mode = MappingMode::SameTracks; StableId activeTrack = 0; std::map<StableId, StableId> pairs;
    std::optional<StableId> target(StableId source) const; std::string describe() const;
};
// One Create edit; errors pianoroll.clipboard_empty, pianoroll.paste_unmapped_track, pianoroll.paste_out_of_range.
Result<NoteEdit> pasteEdit(const Composition& song, const NoteClipboard& clip, int bar, const TrackMapping& map,
                           const EditScope& scope);
Result<NoteEdit> duplicateEdit(const Composition& song, const std::vector<NoteTarget>& selection, const EditScope& scope);
std::vector<StableId> newNotesAfter(const Composition& before, const Composition& after);
}
```

Widget: Ctrl+C, Ctrl+V, Ctrl+Shift+V, Ctrl+D; `setPasteMapping`, `pasteMapping`, `pasteAtBar(int)`, `clipboard()`.
