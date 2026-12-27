#pragma once
// MG-601 Settings window: the one place for the studio's settings, in five sections (AI, Audio and MIDI, Appearance,
// Keyboard, Advanced; Qt-free table mg::shell::settings). Entries are pages embedded in the window (created when their
// section is first shown, through a factory the wiring sets), check boxes and radio buttons bound to the window's own
// checkable commands (the command does the work, so the menu and the window can never disagree), or buttons that run
// the command opening an existing dialog. A search field (Ctrl+F) finds every entry by label, description, section or
// keyword; choosing a result opens its section and focuses the entry. Showing the window or a section contacts no
// provider by itself; a page that looks for a local model on first show (MG-591) does so only when the AI section is
// opened. Contract: specs/601-mg-601-settings-consolidation/contracts/settings-window.md.
#include <QDialog>
#include <QHash>
#include <QPointer>
#include <QString>
#include <functional>

class QAction;
class QLineEdit;
class QListWidget;
class QStackedWidget;
class QVBoxLayout;
class QWidget;

namespace mg::gui {

class MainWindow;

class SettingsWindow : public QDialog {
    Q_OBJECT
public:
    using PageFactory = std::function<QWidget*(QWidget* parent)>;
    explicit SettingsWindow(QWidget* parent = nullptr);
    ~SettingsWindow() override;

    // Seam for the command palette (MG-598) and menus: shows the window with this section (ids "ai", "audio_midi",
    // "appearance", "keyboard", "advanced"). False for an unknown id (the window is not shown then).
    bool openSection(const QString& id);
    // Shows the entry's section and moves focus to the entry's first control.
    bool openEntry(const QString& entryId);
    QString currentSection() const;

    void bindCommand(const QString& objectName, QAction* a);
    void setPageFactory(const QString& pageTarget, PageFactory f);
    QWidget* page(const QString& pageTarget) const;  // the created page, or null before its section was shown
    QWidget* entryWidget(const QString& entryId) const;  // the entry's row in its section

    // Search (also the field): returns the entry ids found, in table order.
    QStringList search(const QString& query);
    QLineEdit* searchField() const { return search_; }
    QListWidget* sectionList() const { return list_; }
    QListWidget* results() const { return results_; }

protected:
    // MG-5007 (ruling 299): the pages hold buttons that remove a key or start a test; Enter in a field presses none of them.
    void keyPressEvent(QKeyEvent* event) override;

private:
    void build();
    void ensurePages(const QString& section);
    void refreshBindings();

    QListWidget* list_ = nullptr;
    QLineEdit* search_ = nullptr;
    QListWidget* results_ = nullptr;
    QStackedWidget* stack_ = nullptr;
    QHash<QString, QWidget*> sectionPages_;
    QHash<QString, QWidget*> entryRows_;
    QHash<QString, QVBoxLayout*> pageHosts_;       // page target -> layout that receives the created page
    QHash<QString, PageFactory> factories_;
    QHash<QString, QPointer<QWidget>> pages_;
    QHash<QString, QPointer<QAction>> commands_;
    bool syncing_ = false;
};

// Installs the window for a studio window (Tools > Settings..., Ctrl+, is created by MainWindow::buildMenus): the page factories (AI settings page MG-591,
// provider parameters MG-588, providers moved in from the AI providers dock on first show, role settings link, sound
// settings link) and the command bindings. Idempotent; returns the window's SettingsWindow.
SettingsWindow* installSettingsWindow(MainWindow* window);
SettingsWindow* settingsWindowFor(MainWindow* window);

}  // namespace mg::gui
