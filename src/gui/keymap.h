#pragma once
// MG-527 keyboard action map: every keyboard binding of the studio window with its scope, access-key path and conflict
// analysis; user overrides (refused when reserved or conflicting) persisted per user in QSettings group "keymap/".
// GUI layer only (mg_core stays Qt-free). Bindings are user preferences, never song or workspace data.
#include <QDialog>
#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>

class QLabel;
class QKeySequenceEdit;
class QMainWindow;
class QPushButton;
class QSettings;
class QTableWidget;

namespace mg::gui {

struct KeyBinding {
    QString id;          // QAction objectName (window commands) or the shortcut's "mgKeyId" property (panel shortcuts)
    QString label;       // menu text without '&' (or the panel shortcut label)
    QString scope;       // "window" or "panel:<dock objectName>"
    QKeySequence defaultKey;
    QKeySequence key;
    bool critical = false;  // menu commands: must stay reachable without a pointer
    QString accessPath;     // access-key chain such as "Alt+V, P, T"; empty when a level has no access key
    QPointer<QObject> target;  // QAction or QShortcut
};

enum class ConflictKind { DuplicateKey, ShadowsMenuAccessKey, DuplicateMenuBarAccessKey, DuplicateMenuAccessKey };

struct AccessKey {
    QString scope;  // "menubar" or the menu title path, e.g. "View/Panels"
    QString id;     // "menu:<path>" or "action:<objectName>"
    QString key;    // one upper-case character, empty when the item has none
};

struct KeyConflict {
    ConflictKind kind;
    QString key;
    QStringList ids;
    QString reason;
};

QString conflictKindName(ConflictKind k);
// A window binding overlaps every scope; a panel binding overlaps only the same panel.
bool scopesOverlap(const QString& a, const QString& b);
// Keys kept for focus movement, menu activation and window close (Tab, Shift+Tab, Esc, F6, Shift+F6, F10, Alt+F4,
// Ctrl+Tab, Ctrl+Shift+Tab).
bool isReservedKey(const QKeySequence& k);
// Deterministic (sorted by key, then ids).
QList<KeyConflict> findConflicts(const QList<KeyBinding>& bindings, const QList<AccessKey>& accessKeys);
// Moves keyboard focus to the first focusable, visible, enabled child of container (else the container). MG-527/MG-528.
bool focusFirstIn(QWidget* container, Qt::FocusReason reason = Qt::ShortcutFocusReason);

class KeyActionMap : public QObject {
    Q_OBJECT
public:
    explicit KeyActionMap(QMainWindow* window);

    const QList<KeyBinding>& bindings() const { return bindings_; }
    const QList<AccessKey>& accessKeys() const { return access_; }
    const KeyBinding* find(const QString& id) const;
    QList<KeyConflict> conflicts() const { return findConflicts(bindings_, access_); }
    QStringList unreachableCritical() const;
    // "<key> or <access path>", or just one of them; empty when the command has neither.
    QString keyboardPath(const QString& id) const;

    struct Outcome {
        bool ok = false;
        QString reason;
    };
    Outcome assign(const QString& id, const QKeySequence& key);  // empty key = clear
    Outcome clear(const QString& id);
    void resetAll();

    // Applies stored overrides; returns and remembers "id: reason" for every skipped entry.
    QStringList load(QSettings& s);
    void save(QSettings& s) const;  // writes only keys that differ from the default
    QStringList lastSkipped() const { return skipped_; }

signals:
    void bindingsChanged();

private:
    QMainWindow* window_;
    QList<KeyBinding> bindings_;
    QList<AccessKey> access_;
    QStringList skipped_;
    void discover();
    Outcome check(int index, const QKeySequence& key) const;
    void apply(int index, const QKeySequence& key);
};

class KeyboardShortcutsDialog : public QDialog {
    Q_OBJECT
public:
    explicit KeyboardShortcutsDialog(KeyActionMap* map, QWidget* parent = nullptr);

protected:
    // MG-528: the key editor would record Shift+Tab (a keyboard trap); Tab and Shift+Tab are reserved and move focus.
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    KeyActionMap* map_;
    QTableWidget* table_;
    QKeySequenceEdit* edit_;
    QPushButton* assign_;
    QPushButton* clear_;
    QPushButton* reset_;
    QLabel* status_;
    void refresh();
    QString currentId() const;
    void report(const KeyActionMap::Outcome& o, const QString& done);
};

}  // namespace mg::gui
