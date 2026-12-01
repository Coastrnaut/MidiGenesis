# Contract: track layer model (MG-409)

```cpp
namespace mg::roll {
struct TrackLayer { StableId trackId; bool visible = true; bool editable = true; std::optional<std::string> color; };
bool isHexColor(std::string_view s);   // ^#[0-9A-Fa-f]{6}$

class TrackLayerModel {
public:
  static constexpr int kVersion = 1;
  static constexpr std::size_t kMaxLayers = 4096;
  static Result<TrackLayerModel> fromSong(const Composition& song);
  Status reconcile(const Composition& song);
  const std::vector<TrackLayer>& layers() const;
  StableId active() const;
  const TrackLayer* find(StableId trackId) const;
  Status setVisible(StableId, bool);
  Status setEditable(StableId, bool);
  Status setActive(StableId);                   // 0 clears
  Status move(StableId, std::size_t index);
  Status setColor(StableId, std::optional<std::string>);
  LayerOrder renderOrder() const;               // MG-407 input
  Json toJson() const;
  static Result<TrackLayerModel> fromJson(const Json&);
};
}
```

Guarantees: no operation reads or writes `Composition` beyond reading track IDs in `fromSong`/`reconcile`; every
failed operation leaves the model unchanged; `fromJson(toJson(m)) == m`.
