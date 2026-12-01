#pragma once
// Command palette (MG-401): Tools > Command palette... (Ctrl+K) in both shells. A popup over the window listing the
// window commands of the MG-527 keyboard action map (plus the studio2 shell commands, which are menu actions too) with
// their menu path, keyboard path and current availability, searched by the Qt-free mg::shell::searchPalette (labels,
// music-term aliases, menu paths). Enter runs the selected command through the same object as its menu (dispatcher
// commands with source "search"); an unavailable command is never run and its reason is shown. Escape closes and
// returns focus. Nothing is stored and nothing is contacted.
#include <QFrame>
#include <QPointer>
#include <vector>

#include "midigenesis/shell/palette.h"

class QAction;
class QLabel;
class QLineEdit;
class QListWidget;

namespace mg::gui {

class MainWindow;

// The palette entries for the window's current state (availability and reasons), menu order. `actions` receives the
// QAction of each entry (same index).
std::vector<mg::shell::PaletteEntry> paletteEntries(MainWindow& w, std::vector<QAction*>* actions = nullptr);

class CommandPalette : public QFrame {
    Q_OBJECT
public:
    explicit CommandPalette(MainWindow* window);
    // Rebuilds the entries, clears the query, shows the popup and focuses the query field.
    void open();
    // Runs the selected entry; false (nothing run) when there is none or it is unavailable.
    bool runSelected();
    QLineEdit* query() const { return query_; }
    QListWidget* results() const { return list_; }
    QLabel* status() const { return status_; }
    const std::vector<mg::shell::PaletteEntry>& entries() const { return entries_; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    MainWindow* w_;
    QLineEdit* query_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* status_ = nullptr;
    std::vector<mg::shell::PaletteEntry> entries_;
    std::vector<QAction*> actions_;
    std::vector<mg::shell::PaletteMatch> matches_;
    QPointer<QWidget> returnFocus_;
    void filter();
    void closePalette();
};

}  // namespace mg::gui
