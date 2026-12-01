# Contract: version diff (MG-383)

Header `include/midigenesis/workspace/version_diff.h` (mg_core).

```cpp
enum class DiffKind { Added, Removed, Modified, Moved };          // added | removed | modified | moved
struct NoteChange { StableId note; DiffKind kind; StableId fromTrack, toTrack; std::vector<std::string> fields;
                    std::optional<Note> before, after; };
struct TrackChange { StableId track; DiffKind kind; std::string name; std::vector<std::string> fields; };
struct ChordChange { Tick start; DiffKind kind; std::vector<std::string> fields; std::optional<ChordEvent> before, after; };
struct SectionChange { int startBar; DiffKind kind; std::vector<std::string> fields; std::optional<Section> before, after; };
struct ConstraintChange { std::string id; DiffKind kind; std::vector<std::string> fields; };
enum class LockSubject { Note, Track, Chord, Section, Region };    // note | track | chord | section | region
struct LockChange { LockSubject subject; std::string identity; bool before, after; };
struct PlanChange { PlanState before, after; std::optional<std::string> beforeHash, afterHash; bool detachReasonChanged; };
struct VersionDiff {
    std::string fromHash, toHash;
    std::vector<NoteChange> notes; std::vector<TrackChange> tracks; std::vector<ChordChange> chords;
    std::vector<SectionChange> sections; std::vector<ConstraintChange> constraints; std::vector<LockChange> locks;
    std::optional<PlanChange> plan; std::vector<std::string> song;
    bool empty() const; std::size_t count(DiffKind) const; std::string summary() const;
};
VersionDiff diffEnvelopes(const RevisionEnvelope& from, const RevisionEnvelope& to);          // pure, never fails
Result<VersionDiff> diffVersions(WorkspaceService&, std::string_view from, std::string_view to);  // ws.diff.unknown
```

Rules:

- Lists sorted by identity: note id, track id, chord start tick, section start bar, constraint id, lock subject then
  identity (numeric identities compared numerically).
- Note fields: articulation, duration, motif, pitch, start, track, velocity (sorted). A note on both sides with a
  different start or track is `moved`; otherwise `modified` when any field differs. The `locked` flag is never a content
  field: it is reported only as a LockChange.
- Track fields: channel, controls (ordered controller list differs), engine, group, muted, name, program, role, solo.
  Notes of an added or removed track are reported as added or removed notes too.
- Chord fields: bass, duration, pitch_classes, roman, root, symbol. Section fields: bars, energy, label, tension, type.
- Constraint fields: hard, kind, owner, rationale, value.
- Region locks: entries of the lock summary's `regions` list; an entry present on one side only is a LockChange.
- Plan: reported when state, plan content hash or detach reason differs; never compiled.
- Song settings: key, key_changes, meters, ppq, tempos, title.
- `diffVersions` resolves each side as: revision id (`rev_...`) -> branch name or id (its head) -> named version (MG-380);
  otherwise `ws.diff.unknown`. Content is read verified (snapshotAt / snapshotNamed). Writes nothing.
