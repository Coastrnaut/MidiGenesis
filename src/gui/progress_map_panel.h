#pragma once
// MG-469 progress map panel: a track x section grid for one stored durable session. Each cell shows one status - not
// started, queued, running, draft, approved or blocked - by symbol, word and theme token colour with the exact number
// of tasks per status; never a percentage, bar or estimate. Selecting a cell lists its tasks (key, role, id, status,
// reason). Reads on open, session change, song change and Refresh; writes, starts and sends nothing. Not docked yet
// (shell integration seam, as MG-444/467/468).
#include <QString>
#include <QStringList>
#include <QWidget>
#include <optional>
#include <vector>

#include "document.h"
#include "midigenesis/orchestration/progress_map.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QTableWidget;

namespace mg::gui {

class ProgressMapPanel : public QWidget {
    Q_OBJECT
public:
    explicit ProgressMapPanel(StudioDocument* doc, QWidget* parent = nullptr);
    void refresh();
    int sessionCount() const;
    bool selectSession(int i);
    int rowCount() const;
    int columnCount() const;
    QString cellText(int row, int column) const;  // "<symbol> <status word>" + counts
    QString cellAccessibleText(int row, int column) const;
    QColor cellColor(int row, int column) const;
    QStringList selectCell(int row, int column);  // task ids listed for the cell ("task:<id>")
    QStringList detailLines() const;
    QString statusText() const;
    const orch::ProgressMap& map() const { return map_; }

private:
    void rebuild();
    void showCell(int row, int column);

    StudioDocument* doc_;
    std::vector<ws::SessionId> sessions_;
    orch::ProgressMap map_;
    QString problem_;
    bool updating_ = false;
    QComboBox* session_ = nullptr;
    QTableWidget* grid_ = nullptr;
    QListWidget* detail_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
