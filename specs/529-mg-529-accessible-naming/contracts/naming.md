# Contract: accessible naming

Core (`midigenesis/pianoroll/naming.h`, Qt-free):

```cpp
namespace mg::roll {
std::string colorWords(Rgba c);                 // "light purple", "dark orange", "grey", ...
std::string_view patternName(FillPattern p);    // "solid", "diagonal", "dots", "cross-hatch"
struct TrackStates { bool muted = false, solo = false, locked = false; };
std::string trackDescription(const TrackStyle& style, std::string_view trackName, std::string_view role, TrackStates s);
}
```

GUI (`accessible_naming.h`):

```cpp
namespace mg::gui {
struct NamingDefect { QString rule, path, name, detail; };
QString spokenName(QWidget* w);                       // QAccessible Name
bool isActionable(QWidget* w);
QList<NamingDefect> namingDefects(QWidget* root);     // root and its descendants in the same window
}
```

`TrackPanel::setColorTheme(roll::Theme)` sets the theme. The Name cell carries `Qt::DecorationRole` (QColor swatch) and `Qt::AccessibleTextRole` (trackDescription).

Inventory: each control has a `spoken_name` field, and `gaps.controls_without_actionable_name` lists the controls without an actionable name.
