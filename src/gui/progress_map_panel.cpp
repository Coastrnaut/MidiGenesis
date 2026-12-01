// MG-469 progress map panel.
#include "progress_map_panel.h"

#include <QComboBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "agent_viz_style.h"
#include "midigenesis/orchestration/agent_viz.h"
#include "midigenesis/orchestration/role_catalog_view.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

ProgressMapPanel::ProgressMapPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("progressMapPanel");
    setAccessibleName(tr("Progress map"));
    auto* root = new QVBoxLayout(this);
    auto* top = new QHBoxLayout();
    auto* sessionLabel = new QLabel(tr("&Session:"), this);
    session_ = new QComboBox(this);
    session_->setObjectName("progressMapSession");
    session_->setAccessibleName(tr("Stored session the progress comes from"));
    sessionLabel->setBuddy(session_);
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName("progressMapRefresh");
    refresh_->setAccessibleName(tr("Read the stored tasks again"));
    top->addWidget(sessionLabel);
    top->addWidget(session_, 1);
    top->addWidget(refresh_);
    root->addLayout(top);
    grid_ = new QTableWidget(this);
    grid_->setObjectName("progressMapGrid");
    grid_->setAccessibleName(tr("Tracks by sections with task status"));
    grid_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid_->setSelectionMode(QAbstractItemView::SingleSelection);
    grid_->setSelectionBehavior(QAbstractItemView::SelectItems);
    grid_->setWordWrap(true);
    root->addWidget(grid_, 2);
    detail_ = new QListWidget(this);
    detail_->setObjectName("progressMapDetail");
    detail_->setAccessibleName(tr("Tasks in the selected cell with their status and reason"));
    root->addWidget(detail_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("progressMapStatus");
    status_->setAccessibleDescription(tr("Progress map status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(refresh_, &QPushButton::clicked, this, &ProgressMapPanel::refresh);
    connect(session_, &QComboBox::currentIndexChanged, this, [this](int) {
        if (!updating_) refresh();
    });
    connect(grid_, &QTableWidget::currentCellChanged, this, [this](int r, int c) { showCell(r, c); });
    if (doc_) connect(doc_, &StudioDocument::changed, this, &ProgressMapPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

void ProgressMapPanel::refresh() {
    std::optional<ws::SessionId> keep;
    if (const int i = session_->currentIndex(); i >= 0 && i < static_cast<int>(sessions_.size())) keep = sessions_[static_cast<std::size_t>(i)];
    sessions_.clear();
    problem_.clear();
    std::vector<QString> labels;
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    if (svc) {
        auto sources = orch::roleCatalogSources(*svc);
        if (sources.ok()) {
            for (const auto& s : sources.value())
                if (s.kind == orch::RoleCatalogSourceKind::Session && s.session) {
                    sessions_.push_back(*s.session);
                    labels.push_back(q(s.label));
                }
        } else {
            problem_ = tr("Stored sessions could not be listed (%1).").arg(q(sources.error().code));
        }
    }
    int pick = sessions_.empty() ? -1 : 0;
    for (std::size_t i = 0; i < sessions_.size() && keep; ++i)
        if (sessions_[i] == *keep) pick = static_cast<int>(i);
    updating_ = true;
    session_->clear();
    for (const auto& l : labels) session_->addItem(l);
    session_->setCurrentIndex(pick);
    updating_ = false;
    map_ = doc_ ? orch::buildProgressMap(doc_->comp(), nullptr) : orch::ProgressMap{};
    if (svc && pick >= 0) {
        auto m = orch::progressMapFor(*svc, sessions_[static_cast<std::size_t>(pick)]);
        if (m.ok())
            map_ = std::move(m).value();
        else
            problem_ = tr("The session could not be read (%1): %2. No status is shown.").arg(q(m.error().code), q(m.error().message));
    }
    rebuild();
}

void ProgressMapPanel::rebuild() {
    const int keepRow = grid_->currentRow(), keepCol = grid_->currentColumn();
    grid_->clear();
    grid_->setRowCount(static_cast<int>(map_.rows.size()));
    grid_->setColumnCount(static_cast<int>(map_.columns.size()));
    QStringList rowNames, colNames;
    for (const auto& r : map_.rows) rowNames << (r.missing ? tr("%1 (not in the song)").arg(q(r.name)) : q(r.name));
    for (const auto& c : map_.columns)
        colNames << (c.outside ? tr("Outside sections") : tr("%1 (bars %2-%3)").arg(q(c.label)).arg(c.fromBar).arg(c.toBar));
    grid_->setVerticalHeaderLabels(rowNames);
    grid_->setHorizontalHeaderLabels(colNames);
    for (std::size_t r = 0; r < map_.rows.size(); ++r)
        for (std::size_t c = 0; c < map_.columns.size(); ++c) {
            const auto& cell = map_.cell(r, c);
            const auto word = orch::progressStatusWord(cell.status);
            const auto cue = orch::vizCue(word);
            auto* item = new QTableWidgetItem(QString::fromUtf8(cue.symbol.data(), static_cast<qsizetype>(cue.symbol.size())) + QLatin1Char(' ') +
                                              q(cell.text()));
            item->setForeground(agentVizColor(this, cue.colorToken));
            item->setData(Qt::AccessibleTextRole, q(map_.cellLabel(r, c)));
            item->setToolTip(q(map_.cellLabel(r, c)));
            grid_->setItem(static_cast<int>(r), static_cast<int>(c), item);
        }
    grid_->resizeColumnsToContents();
    grid_->setAccessibleDescription(q(map_.text()));
    auto* svc = doc_ ? doc_->workspaceService() : nullptr;
    QString status;
    if (!svc)
        status = tr("Every cell is not started: task progress is recorded only in a song workspace; open or create one.");
    else if (!problem_.isEmpty())
        status = problem_;
    else if (sessions_.empty())
        status = tr("Every cell is not started: this song workspace has no stored orchestration session yet.");
    else
        status = tr("%1 task(s), %2 cancelled (not counted). Cells: %3 blocked, %4 running, %5 draft, %6 queued, %7 approved, %8 not started.")
                     .arg(map_.tasks)
                     .arg(map_.cancelled)
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::Blocked))
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::Running))
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::Draft))
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::Queued))
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::Approved))
                     .arg(map_.cellsWithStatus(orch::ProgressStatus::NotStarted));
    status_->setText(status);
    if (grid_->rowCount() > 0 && grid_->columnCount() > 0) {
        const int r = keepRow >= 0 && keepRow < grid_->rowCount() ? keepRow : 0;
        const int c = keepCol >= 0 && keepCol < grid_->columnCount() ? keepCol : 0;
        grid_->setCurrentCell(r, c);
        showCell(r, c);
    } else {
        detail_->clear();
    }
}

void ProgressMapPanel::showCell(int row, int column) {
    detail_->clear();
    if (row < 0 || column < 0 || row >= static_cast<int>(map_.rows.size()) || column >= static_cast<int>(map_.columns.size())) return;
    const auto& cell = map_.cell(static_cast<std::size_t>(row), static_cast<std::size_t>(column));
    if (cell.tasks.empty()) {
        detail_->addItem(tr("No task covers this cell: not started."));
        return;
    }
    for (const auto& t : cell.tasks)
        detail_->addItem(tr("%1 (%2) %3 - %4: %5")
                             .arg(q(t.key), q(t.role), q(t.taskId), q(std::string(orch::progressStatusWord(t.status))), q(t.reason)));
}

int ProgressMapPanel::sessionCount() const { return session_->count(); }
bool ProgressMapPanel::selectSession(int i) {
    if (i < 0 || i >= session_->count()) return false;
    session_->setCurrentIndex(i);
    return true;
}
int ProgressMapPanel::rowCount() const { return grid_->rowCount(); }
int ProgressMapPanel::columnCount() const { return grid_->columnCount(); }
QString ProgressMapPanel::cellText(int row, int column) const {
    auto* it = grid_->item(row, column);
    return it ? it->text() : QString();
}
QString ProgressMapPanel::cellAccessibleText(int row, int column) const {
    auto* it = grid_->item(row, column);
    return it ? it->data(Qt::AccessibleTextRole).toString() : QString();
}
QColor ProgressMapPanel::cellColor(int row, int column) const {
    auto* it = grid_->item(row, column);
    return it ? it->foreground().color() : QColor();
}
QStringList ProgressMapPanel::selectCell(int row, int column) {
    grid_->setCurrentCell(row, column);
    QStringList ids;
    if (row < 0 || column < 0 || row >= static_cast<int>(map_.rows.size()) || column >= static_cast<int>(map_.columns.size())) return ids;
    for (const auto& t : map_.cell(static_cast<std::size_t>(row), static_cast<std::size_t>(column)).tasks) ids << "task:" + q(t.taskId);
    return ids;
}
QStringList ProgressMapPanel::detailLines() const {
    QStringList l;
    for (int i = 0; i < detail_->count(); ++i) l << detail_->item(i)->text();
    return l;
}
QString ProgressMapPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
