#pragma once
// MG-538 shortcut help: a searchable keyboard reference built from the live keyboard action map (MG-527), so every
// row shows the key that is actually bound now (user overrides included), in the platform's native, translated key
// names (QKeySequence::NativeText). Also lists the layered piano roll's note keys (MG-530) and the focus keys
// (MG-528), and puts each command's current key into its tooltip as a context hint. GUI layer only; reads only.
#include <QDialog>
#include <QPointer>
#include <QList>
#include <QString>
#include <QStringList>

class QLabel;
class QLineEdit;
class QTableWidget;

namespace mg::gui {

class KeyActionMap;

struct KeyReferenceRow {
    QString section;  // "Commands", "Panel", "Piano roll", "Focus"
    QString command;
    QString keys;     // native text, may be empty
    QString path;     // menu access path, may be empty
    QString id;       // binding id for commands, empty for fixed keys
};

// Fixed (not remappable) keys handled by widgets: the layered roll's note keys and the focus keys. Same text as the
// "Layered piano roll" and focus sections of docs/lab/engineering/rounds/round3/ux/keyboard.md.
QList<KeyReferenceRow> fixedKeyRows();
// Every binding of the map (native key text) followed by fixedKeyRows().
QList<KeyReferenceRow> keyReferenceRows(const KeyActionMap& map);
// Case-insensitive match on any word of the query against section, command, keys and path.
bool matchesQuery(const KeyReferenceRow& row, const QString& query);
// Tooltip context hints: "<command> (<key>)" for every window command with a key; restored when the key is cleared.
void applyShortcutHints(const KeyActionMap& map);

class KeyboardReferenceDialog : public QDialog {
    Q_OBJECT
public:
    explicit KeyboardReferenceDialog(KeyActionMap* map, QWidget* parent = nullptr);
    void setQuery(const QString& q);
    int visibleRows() const;
    int totalRows() const;
    QTableWidget* table() const { return table_; }
    QLineEdit* search() const { return search_; }
    QString countText() const;
    void refresh();  // re-read the live map
    // MG-568 follow-up (KJ-F7): the control that had focus when the reference was opened; it gets focus back when the
    // reference closes (Escape, Close, the window's close button). Cleared when that control is deleted.
    void setReturnFocusWidget(QWidget* w);
    QWidget* returnFocusWidget() const { return returnFocus_.data(); }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void done(int r) override;

private:
    KeyActionMap* map_;
    QLineEdit* search_;
    QTableWidget* table_;
    QLabel* count_;
    QList<KeyReferenceRow> rows_;
    QPointer<QWidget> returnFocus_;
    void applyFilter();
    bool focusFirstShownRow();
};

}  // namespace mg::gui
