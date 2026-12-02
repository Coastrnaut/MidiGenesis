# Contract: Settings window (MG-601)

## Qt-free (`include/midigenesis/shell/settings_catalog.h`)

```cpp
namespace mg::shell::settings {
enum class EntryKind : std::uint8_t { Page, Toggle, Choice, Command };
struct Section { std::string_view id, label, purpose; };
struct Entry { std::string_view id, section, label, description, keywords; EntryKind kind; std::string_view target;
               std::vector<std::string_view> items; };
const std::vector<Section>& sections();  const std::vector<Entry>& entries();
const Section* findSection(std::string_view);  const Entry* findEntry(std::string_view);
std::vector<const Entry*> entriesOf(std::string_view section);
const Entry* entryForItem(std::string_view catalogueItem);
std::vector<std::string_view> targetsOf(const Entry&);
std::vector<const Entry*> search(std::string_view query);
std::vector<std::string> validate();
}
```

## Qt (`src/gui/settings_window.h`)

```cpp
class SettingsWindow : public QDialog {            // objectName "settingsWindow", non-modal
  bool openSection(const QString& id);            // palette/menus seam; false for unknown ids
  bool openEntry(const QString& entryId);         // section + focus in the entry
  QString currentSection() const;
  void bindCommand(const QString& objectName, QAction*);
  void setPageFactory(const QString& page, std::function<QWidget*(QWidget*)>);
  QWidget* page(const QString& page) const;  QWidget* entryWidget(const QString& entryId) const;
  QStringList search(const QString& query);       // also the field (Ctrl+F)
};
SettingsWindow* installSettingsWindow(MainWindow*);  // idempotent; Tools > Settings... (Ctrl+,) "actionSettings"
SettingsWindow* settingsWindowFor(MainWindow*);
```

Object names: controls `settingsControl_<command>`, rows `settingsEntry_<entry>`, sections `settingsSection_<id>`.

`AiConnectionWiring`: `AiSettingsPage* createAiSettingsPage(QWidget* parent)` (the wiring's key tester and detection
seams); `openAiSettings()` returns the Settings page when a Settings window is installed.

## Invariants

Controls act only through commands; showing the window or a section contacts no provider (the AI page is created when
the AI section is shown); no credential is displayed or stored by the window.
