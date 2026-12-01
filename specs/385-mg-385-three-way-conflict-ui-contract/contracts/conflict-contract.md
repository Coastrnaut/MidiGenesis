# Contract: three-way conflict view and resolution (MG-385)

Header `include/midigenesis/workspace/merge_conflicts.h` (mg_core).

```cpp
enum class ConflictChoice { KeepCurrent, TakeIncoming, TakeBase, Manual };  // keep_current | take_incoming | take_base | manual
struct ConflictRow {
    std::string key;            // "<kind>:<identity>", unique in a staged merge
    MergeItemKind kind;
    std::string title;          // "Note 42 (track 3)", "Track 7", "Chord at tick 1920", "Section at bar 3", "Constraint mood", "Plan"
    std::string reason, reasonText;
    std::string baseText, currentText, incomingText;  // "(absent)" when missing on that side
    std::vector<ConflictChoice> options;              // KeepCurrent first
};
std::vector<ConflictRow> conflictRows(const StagedMerge&);          // never fails, staged order
std::string describeMergeValue(MergeItemKind, const MergeValue&);   // plain one-line text
struct ConflictResolution { std::string key; ConflictChoice choice; std::optional<MergeValue> manual; };
Result<StagedMerge> resolveConflicts(const StagedMerge&, const std::vector<ConflictResolution>&);
```

Rules:

- Options: keep current always; take incoming, take base and manual except for plan rows and `locked` rows.
- resolveConflicts: exactly one resolution per row; unknown, duplicate, missing, disallowed choice or a manual value of
  another kind (or more than one kind set) -> `ws.merge.resolution`; a note on a track missing from the result ->
  `ws.merge.track`; the rebuilt envelope (MG-328 rules over the current version, locks recomputed) must not change
  locked material of the current version -> `ws.merge.locked`. Returns a staged merge with no conflicts and `resolved`
  = "<key>=<choice>" entries; writes nothing.
- Texts contain musical values, ids and names only (no paths, prompts or credentials).
- No ancestor: MG-384 refuses (`ws.merge.no_ancestor`) before any row exists.

Studio (src/gui): `StudioDocument::stageMerge(source, scope, error*)`, `commitMerge(staged, resolutions, label, error*)`,
`versionNames()`; `MergeDialog` (objectName `mergeDialog`; `mergeSource`, `mergeScope`, `mergePrepare`, `mergeConflicts`,
`mergeCommit`, `mergeStatus`); MainWindow action `actionMergeFromBranch` "Merge from branch..." in the Edit menu.
