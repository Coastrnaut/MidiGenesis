# Contract: Simple and professional levels (MG-602)

```cpp
namespace mg::shell::levels {
struct ItemFacts { std::string_view id; bool primary; bool newUser; std::string_view homeType; };
struct Override { std::string_view id; Level level; std::string_view reason; };
const std::vector<Override>& overrides();
Level minimumLevel(const ItemFacts&);
bool visibleAt(const ItemFacts&, Level);
const std::vector<std::string_view>& simpleItems();
const std::vector<std::string_view>& catalogueItems();
bool itemVisibleAt(std::string_view catalogueId, Level);  // uncatalogued ids: shown at both levels
}

namespace mg::gui {
class LevelPresenter : public QObject {          // objectName "levelPresenter", child of the MainWindow
  void apply(mg::shell::Level);                  // view only
  mg::shell::Level applied() const;
  QStringList closedDocks() const;
  void addReviewHub(ReviewHub*);                 // MG-600 join: the hub follows the level and rule
};
LevelPresenter* installLevelPresenter(MainWindow*);  // Studio 2.0 only; idempotent
}
```

Invariants: no song, revision, selection, lock, transport or panel-content change; Settings never filtered; explicit
panel requests at Simple are honoured.
