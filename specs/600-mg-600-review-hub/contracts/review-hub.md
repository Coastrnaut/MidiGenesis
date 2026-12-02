# Contract: Review hub (MG-600)

## Qt-free (`include/midigenesis/shell/review_hub.h`, mg_core)

```cpp
namespace mg::shell::review {
enum class ActionKind : std::uint8_t { Command, View, Inbox };
struct Section { std::string_view id, label, purpose; int key; };
struct View    { std::string_view id, section, label, item; };
struct Action  { std::string_view id, section, label; char letter; ActionKind kind; std::string_view target, subview, item; };
struct Route   { std::string_view section, view, action; int steps; };

const std::vector<Section>& sections();
const std::vector<View>& views();
const std::vector<Action>& actions();
const Section* findSection(std::string_view id);
std::vector<const View*> viewsOf(std::string_view section);
std::vector<const Action*> actionsOf(std::string_view section);
std::optional<Route> routeFor(std::string_view catalogueItem);   // 46 Review items
std::vector<std::string_view> routedItems();                      // every item routeFor knows
std::string_view historySection();                                // "history" (Ctrl+5)
std::string_view defaultSection();                                // "approvals"
std::vector<std::string> validate();                              // empty when the table is consistent
}
```

## Qt (`src/gui/review_hub.h`)

```cpp
class ReviewHub : public QWidget {
  // objectName "reviewHub"; section list "reviewSections"; action bar "reviewActions_<section>";
  // buttons "reviewAction_<action>"; view tabs "reviewViews_<section>"; placeholders "reviewPlaceholder_<view>"
  explicit ReviewHub(QSettings* prefs = nullptr, QWidget* parent = nullptr);
  bool showSection(const QString& id);             // also reveals a level-hidden section
  bool showHistory();                              // Ctrl+5 seam
  QString currentSection() const;
  bool adoptView(const QString& viewId, QWidget* w);   // moves w in; false for unknown id/null
  QWidget* view(const QString& viewId) const;
  bool viewHere(const QString& viewId) const;       // false when taken elsewhere
  bool showView(const QString& viewId);             // brings it back ("Show here") and to front
  void bindCommand(const QString& objectName, QAction* a);
  void setInnerTabSelector(const QString& viewId, std::function<bool(const QString&)> select);
  bool trigger(const QString& actionId);            // same path as the button
  QAbstractButton* actionButton(const QString& id) const;
  void setLevel(mg::shell::Level l);                // MG-602: view-only filter
  mg::shell::Level level() const;
  bool sectionVisible(const QString& id) const; bool actionVisible(const QString& id) const;
signals: void sectionChanged(const QString& id);
};
```

`ReviewHubWiring` (`src/gui/review_hub_wiring.h`): `ReviewHub* buildReviewHub(MainWindow*, QWidget* parent)` — creates
the hub with the window's settings, adopts the views listed above from the Studio 2.0 window and binds every command.
Join point for MG-596: `StudioPages::addToPage(review, hub)`; Ctrl+5 → `hub->showHistory()`.

## Invariants

- Showing the hub or switching sections changes no song, revision, selection, lock or transport state.
- Commands run only when the window's own action is enabled.
- No network object is created.
