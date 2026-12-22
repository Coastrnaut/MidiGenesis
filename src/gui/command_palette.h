#pragma once
// Command palette (MG-401, catalogue entries MG-598): Tools > Command palette... (Ctrl+K) in both shells. A popup over
// the window listing every window command, every catalogued panel ("Open panel: ...") and every catalogued setting
// ("Settings: ..."), each with its category, the MG-584 catalogue help text as its one-line description, its keyboard
// path and its current availability. Entries are built at open time from the live QActions (the MG-527 keyboard action
// map plus menu commands outside it) and the catalogue embedded in mg_core (mg::shell::buildCataloguePalette), so the
// palette cannot drift from the menus or the catalogue (CTest test_palette_catalogue). Search is the Qt-free
// mg::shell::searchPalette (labels, aliases, menu paths, categories, description words). Enter runs a command through
// the same object as its menu (dispatcher commands with source "search"), opens a panel through the panel route and a
// setting through the settings route; an unavailable entry is never run and its reason is shown. Escape closes and
// returns focus. Nothing is contacted. MG-2789: the palette remembers what the person ran (recent ids and use counts,
// settings key palette/history, written only when an entry runs) and ranks with it; after a panel entry opens its
// panel, keyboard focus moves into that panel.
#include <QFrame>
#include <QPointer>
#include <functional>
#include <vector>

#include "midigenesis/shell/palette.h"

class QAction;
class QLabel;
class QLineEdit;
class QListWidget;

namespace mg::gui {

class MainWindow;

// MG-401 layer: the key map's window commands for the window's current state (availability and reasons), menu order.
// `actions` receives the QAction of each entry (same index).
std::vector<mg::shell::PaletteEntry> paletteEntries(MainWindow& w, std::vector<QAction*>* actions = nullptr);

// MG-598: the live window commands (key map commands, then menu commands outside the key map) and the full catalogue
// palette of the window's shell (built with the default panel availability of palette_routes.h).
std::vector<mg::shell::LiveCommand> liveCommands(MainWindow& w);
mg::shell::CataloguePalette cataloguePalette(MainWindow& w);

// MG-598 seams: how a panel entry opens its panel (MG-597 Panels tab may replace it) and how a settings entry opens
// its settings place (MG-601 Settings window replaces it). Return false when nothing was opened.
using PanelRoute = std::function<bool(const QString& catalogueId)>;
using SettingsRoute = std::function<bool(const QString& section, const QString& catalogueId)>;

class CommandPalette : public QFrame {
    Q_OBJECT
public:
    explicit CommandPalette(MainWindow* window);
    void setPanelRoute(PanelRoute route);
    void setSettingsRoute(SettingsRoute route);
    void resetRoutes();  // back to the default routes (src/gui/palette_routes.h)
    // Rebuilds the entries, clears the query, shows the popup and focuses the query field.
    void open();
    // Runs the selected entry; false (nothing run) when there is none or it is unavailable. MG-2469: refused (nothing
    // run or sent) when the song changed since the entries were built; the list is then rebuilt and the query kept.
    bool runSelected();
    QLineEdit* query() const { return query_; }
    QListWidget* results() const { return list_; }
    QLabel* status() const { return status_; }
    const std::vector<mg::shell::PaletteEntry>& entries() const { return entries_; }
    // MG-2789: the history loaded at the last open() (and updated by the last run).
    const mg::shell::PaletteHistory& history() const { return history_; }
    // The palette's rows in display order (search with the history), as entry indices.
    const std::vector<mg::shell::PaletteMatch>& matches() const { return matches_; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void showSelection();  // MG-1650: "N result(s). Selected: <target>" for the current row
    MainWindow* w_;
    QLineEdit* query_ = nullptr;
    QListWidget* list_ = nullptr;
    QLabel* status_ = nullptr;
    std::vector<mg::shell::PaletteEntry> entries_;
    std::vector<mg::shell::PaletteMatch> matches_;
    mg::shell::PaletteHistory history_;
    void loadHistory();
    void recordRun(const std::string& id);
    QPointer<QWidget> returnFocus_;
    PanelRoute panelRoute_;
    SettingsRoute settingsRoute_;
    bool catalogueOk_ = true;
    QString builtAt_;  // MG-2469: the song revision the entries describe (empty: no song)
    QString currentRevision() const;
    void filter();
    void closePalette(bool restoreFocus = true);
};

}  // namespace mg::gui
