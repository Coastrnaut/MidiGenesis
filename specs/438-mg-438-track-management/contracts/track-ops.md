# Contract: track operations (Qt-free, `mg::arrange`)

```cpp
Status renameTrack(Composition& c, StableId id, std::string name);
Status moveTrack(Composition& c, StableId id, std::size_t index);
Result<AddedTrack> addTrack(Composition& c, const NewTrack& t);
Result<RemovalConfirmation> prepareRemoval(const Composition& c, StableId id);
Status removeTrack(Composition& c, const RemovalConfirmation& confirmation);
Status setTrackInstrument(Composition& c, StableId id, int program);
Status setTrackGroup(Composition& c, const std::vector<StableId>& ids, std::string group);
std::vector<std::string> trackGroups(const Composition& c);  // sorted unique non-empty labels
Status setTrackColor(roll::TrackLayerModel& layers, const roll::TrackPalette& p, roll::Theme t, StableId id,
                     std::optional<std::string> color);  // nullopt = palette colour
```

- Every failing call leaves its input unchanged.
- The studio applies song operations with `StudioDocument::apply(label, op)`, one undo step per call. The MG-327
  bridge calls the same functions inside a revision transaction.
- The removal UI must call `prepareRemoval`, show `RemovalConfirmation::text()`, and call `removeTrack` only after an
  explicit "Remove track" choice.
