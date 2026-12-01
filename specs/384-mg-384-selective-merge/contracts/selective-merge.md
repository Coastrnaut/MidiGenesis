# Contract: selective merge (MG-384)

Header `include/midigenesis/workspace/selective_merge.h` (mg_core); bridge addition in `document_bridge.h`.

```cpp
struct MergeScope { std::vector<StableId> tracks; std::optional<Tick> begin, end; bool chords, sections, constraints; };
Status validateMergeScope(const MergeScope&);                                  // ws.merge.scope
enum class MergeItemKind { Track, Note, Chord, Section, Constraint, Plan };     // track | note | chord | section | constraint | plan
struct MergeValue { std::optional<Note> note; StableId noteTrack; std::optional<Track> track; std::optional<ChordEvent> chord;
                    std::optional<Section> section; std::optional<orch::IntentConstraint> constraint;
                    std::optional<std::string> planHash; bool present() const; };
struct MergeConflict { MergeItemKind kind; std::string identity, reason; MergeValue base, current, incoming; };
struct StagedMerge { BranchRecord target; RevisionId baseRevision, currentRevision, incomingRevision; std::string currentToken;
                     MergeScope scope; RevisionEnvelope current, proposed; std::vector<MergeConflict> conflicts;
                     std::vector<std::string> applied, resolved; std::vector<std::pair<StableId, StableId>> renumbered;
                     bool clean() const; };
Status applyMergeValue(RevisionEnvelope&, MergeItemKind, const std::string& identity, const MergeValue&);  // ws.merge.track
Result<StagedMerge> mergeEnvelopes(const RevisionEnvelope* base, const RevisionEnvelope& current,
                                   const RevisionEnvelope& incoming, const MergeScope&);   // ws.merge.no_ancestor, ws.merge.locked
Result<StagedMerge> stageMerge(WorkspaceService&, std::string_view target, std::string_view incoming, const MergeScope&);
Result<CommitResult> commitMerge(DocumentBridge& person, const StagedMerge&, std::string label);  // ws.merge.conflicts
// DocumentBridge:
Result<CommitResult> merge(RevisionEnvelope merged, std::string_view baseToken, std::vector<RevisionId> parents,
                           std::string label, const std::optional<BranchId>& origin = std::nullopt);
```

Rule table per item (b = base, c = current, i = incoming; equality of the whole item value, lock flags included):

| Case | Result |
|---|---|
| i == b, or c == i | keep c |
| c == b, i != b, item (or its track, or a covering region lock) locked in c | conflict `locked` (c kept) |
| c == b, i != b | take i (`applied`) |
| otherwise | conflict `both_changed` / `delete_modify` / `add_add` (c kept) |
| note absent in b, present in c and i with different values | i renumbered (new id), both kept |
| track removed in i, c unchanged since b | removed only when none of its notes differ from b, else `delete_modify` |
| plan state or plan hash of i differs from b and from c | conflict `plan_not_merged` (never merged) |
| note on a track missing in the result | conflict `missing_track` |

Scope: a note is in scope when on any side its track is in `tracks` (empty = all) and its start is in `[begin, end)`
(no region = whole song). Chords (by start) and sections (by start bar, converted with the current time map) only when
asked and in the region; constraints only when asked. Errors of stageMerge: ws.merge.scope, ws.merge.unknown,
ws.merge.no_ancestor (no common ancestor or unreadable ancestor content), ws.merge.nothing (incoming already an
ancestor of the target head), content errors. Lists sorted: conflicts by kind then identity (numeric identities
numerically), applied lexicographically.
