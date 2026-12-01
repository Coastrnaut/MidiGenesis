#pragma once
// MG-444 agent overlay panel: a track x section grid of the song in which each cell names the stored tasks, proposals and
// candidates that touch it, with stored status words and exact note counts (never a percentage). Selecting a cell lists
// the real ids (proposal id, candidate revision id, draft branch) of everything in it; nothing here writes. Reads the
// song workspace (attached mode); without a workspace it says that AI work is recorded only in a workspace. Not docked
// yet (the studio shell hosts it later, MG-392..406).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "document.h"
#include "midigenesis/arrange/agent_overlay.h"
#include "midigenesis/timeline/hierarchy.h"

class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class AgentOverlayPanel : public QWidget {
    Q_OBJECT
public:
    explicit AgentOverlayPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();                       // re-reads the workspace
    int rowCount() const;
    int columnCount() const;
    QString cellText(int row, int column) const;
    // Selects a cell (as a click would) and returns the ids listed for it: "proposal:<id>", "revision:<id>",
    // "branch:<name>", "task:<n>".
    QStringList selectCell(int row, int column);
    QStringList detailLines() const;
    QString statusText() const;
    const arrange::AgentOverlay& overlay() const { return overlay_; }
    // MG-531: the whole arrangement (tracks by sections with recorded work) as text; also the grid's description.
    QString arrangementListing() const { return listing_; }

private:
    void rebuildGrid();
    void showCell(int row, int column);
    QString spokenCell(int track, int section, const tl::Timeline* timeline) const;
    QString arrangementListingText(const tl::Timeline& timeline) const;
    QString listing_;

    StudioDocument* doc_;
    arrange::AgentOverlay overlay_;
    std::vector<int> rowTrack_;    // grid row -> overlay track index (-1 harmony, -2 tracks the song lacks)
    std::vector<int> colSection_;  // grid column -> overlay section index (-1 outside sections)
    QTableWidget* grid_ = nullptr;
    QListWidget* detail_ = nullptr;
    QListWidget* unscoped_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
