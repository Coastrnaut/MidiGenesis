#pragma once
// MG-467 role catalog panel: the 20 role contracts with their real capabilities and, for a chosen stored source (a
// durable orchestration session, the studio's composer session, or none), one status per role - available, assigned,
// skipped, completed, contract only or unknown - shown by symbol, word and theme token colour, with exact task counts.
// Reads the song workspace (attached mode) on open, source change, song change and Refresh; never polls, writes, starts
// or sends anything. Without a workspace it shows capabilities and says that work is recorded only in a song workspace.
// Not docked yet (the shell integration owner hosts it, as with the MG-444 overlay panel).
#include <QString>
#include <QStringList>
#include <QWidget>
#include <vector>

#include "document.h"
#include "midigenesis/orchestration/role_catalog_view.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;

namespace mg::gui {

class RoleCatalogPanel : public QWidget {
    Q_OBJECT
public:
    explicit RoleCatalogPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();  // re-reads the sources and the selected source's catalog
    int sourceCount() const;
    QString sourceLabel(int i) const;
    bool selectSource(int i);
    int roleCount() const;
    QString roleText(int row) const;   // the list line: "<symbol> <title> - <word> (<counts>)"
    QColor roleColor(int row) const;   // the token colour the line is drawn in
    bool selectRole(int row);
    QString detailText() const;
    QString statusText() const;
    QString listingText() const { return listing_; }  // whole catalog as text (accessible description)
    const orch::RoleCatalog& catalog() const { return catalog_; }

private:
    void rebuild();
    void showRole(int row);

    StudioDocument* doc_;
    std::vector<orch::RoleCatalogSource> sources_;
    orch::RoleCatalog catalog_;
    QString listing_;
    bool updating_ = false;
    QComboBox* source_ = nullptr;
    QListWidget* roles_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
