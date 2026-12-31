// MG-444 agent overlay panel.
#include "agent_overlay_panel.h"

#include "midigenesis/arrange/accessible_arrangement.h"
#include "midigenesis/timeline/status_words.h"

#include "accessible_naming.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
}  // namespace

AgentOverlayPanel::AgentOverlayPanel(StudioDocument* doc, QWidget* parent) : QWidget(parent), doc_(doc) {
    setObjectName("agentOverlayPanel");
    setAccessibleName(tr("AI work on tracks and sections"));
    auto* root = new QVBoxLayout(this);
    grid_ = new QTableWidget(this);
    grid_->setObjectName("agentOverlayGrid");
    grid_->setAccessibleName(tr("Tracks by sections with pending AI changes"));
    grid_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    grid_->setSelectionMode(QAbstractItemView::SingleSelection);
    grid_->setSelectionBehavior(QAbstractItemView::SelectItems);
    root->addWidget(grid_, 2);
    detail_ = new QListWidget(this);
    detail_->setObjectName("agentOverlayDetail");
    detail_->setAccessibleName(tr("Tasks, proposals and candidates in the selected cell, with their ids"));
    root->addWidget(detail_, 1);
    unscoped_ = new QListWidget(this);
    unscoped_->setObjectName("agentOverlayUnscoped");
    unscoped_->setAccessibleName(tr("AI work without a recorded track or section"));
    root->addWidget(unscoped_, 1);
    auto* row = new QHBoxLayout();
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName("agentOverlayRefresh");
    refresh_->setAccessibleName(tr("Read the stored AI work again"));
    row->addWidget(refresh_);
    row->addStretch(1);
    root->addLayout(row);
    status_ = new QLabel(this);
    status_->setObjectName("agentOverlayStatus");
    status_->setAccessibleDescription(tr("AI overlay status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(refresh_, &QPushButton::clicked, this, &AgentOverlayPanel::refresh);
    connect(grid_, &QTableWidget::currentCellChanged, this, [this](int r, int c) { showCell(r, c); });
    connect(doc_, &StudioDocument::changed, this, &AgentOverlayPanel::refresh);
    refresh();
    exposeLabelTextTree(this);
}

void AgentOverlayPanel::refresh() {
    overlay_ = {};
    auto* svc = doc_->workspaceService();
    if (!svc) {
        status_->setText(tr("No song workspace is open: tasks, proposals and candidates are recorded only in a workspace."));
        rebuildGrid();
        return;
    }
    auto o = arrange::agentOverlayFor(*svc, "main");
    if (!o.ok()) {
        status_->setText(tr("AI work could not be read: %1").arg(q(o.error().message)));
        rebuildGrid();
        return;
    }
    overlay_ = std::move(o).take();
    int changes = 0, tasks = 0;
    for (const auto& it : overlay_.items) (it.kind == arrange::OverlayItemKind::Task ? tasks : changes)++;
    status_->setText(tr("%1 stored proposal(s) or candidate(s) and %2 task(s). Statuses are the stored states; no progress estimates.")
                         .arg(changes)
                         .arg(tasks));
    rebuildGrid();
}

void AgentOverlayPanel::rebuildGrid() {
    const Composition& c = doc_->comp();
    rowTrack_.clear();
    colSection_.clear();
    for (int i = 0; i < int(c.tracks.size()); ++i) rowTrack_.push_back(i);
    rowTrack_.push_back(-1);
    if (overlay_.cellAt(-2, -1) || std::any_of(overlay_.cells.begin(), overlay_.cells.end(), [](const auto& x) { return x.track == -2; }))
        rowTrack_.push_back(-2);
    for (int s = 0; s < int(c.sections.size()); ++s) colSection_.push_back(s);
    colSection_.push_back(-1);
    auto built = tl::Timeline::build(c);
    const tl::Timeline* timeline = built.ok() ? &built.value() : nullptr;
    const QSignalBlocker b(grid_);
    grid_->clear();
    grid_->setRowCount(int(rowTrack_.size()));
    grid_->setColumnCount(int(colSection_.size()));
    QStringList rows, cols;
    for (int t : rowTrack_) rows << (t >= 0 ? q(c.tracks[std::size_t(t)].name) : t == -1 ? tr("Harmony") : tr("New tracks"));
    for (int s : colSection_) cols << (s >= 0 ? q(c.sections[std::size_t(s)].label) : tr("Outside sections"));
    grid_->setVerticalHeaderLabels(rows);
    grid_->setHorizontalHeaderLabels(cols);
    for (int r = 0; r < grid_->rowCount(); ++r)
        for (int col = 0; col < grid_->columnCount(); ++col) {
            const auto* cell = overlay_.cellAt(rowTrack_[std::size_t(r)], colSection_[std::size_t(col)]);
            auto* it = new QTableWidgetItem(cell ? q(overlay_.cellText(*cell)) : QString());
            it->setData(Qt::AccessibleTextRole, spokenCell(rowTrack_[std::size_t(r)], colSection_[std::size_t(col)], timeline));
            grid_->setItem(r, col, it);
        }
    // MG-531: the whole arrangement as text, read with the grid's description.
    listing_ = timeline ? arrangementListingText(*timeline) : QString();
    grid_->setAccessibleDescription(listing_);
    unscoped_->clear();
    for (auto i : overlay_.unscoped) {
        const auto& it = overlay_.items[i];
        unscoped_->addItem(tr("%1 %2 - role %3, status %4%5")
                               .arg(q(std::string(arrange::overlayItemKindName(it.kind))), q(it.id), q(it.role), q(it.status),
                                    it.note.empty() ? QString() : QStringLiteral(" (") + q(it.note) + QStringLiteral(")")));
    }
    detail_->clear();
}

QString AgentOverlayPanel::arrangementListingText(const tl::Timeline& timeline) const {
    const bool workspace = doc_->workspaceService() != nullptr;
    return q(arrange::arrangementListing(doc_->comp(), timeline, workspace ? &overlay_ : nullptr));
}

// MG-531: a cell is spoken with its track, section and bars and the recorded work (stored status words only).
QString AgentOverlayPanel::spokenCell(int track, int section, const tl::Timeline* timeline) const {
    const Composition& c = doc_->comp();
    const bool workspace = doc_->workspaceService() != nullptr;
    const auto* cell = overlay_.cellAt(track, section);
    if (track >= 0 && section >= 0 && timeline)
        return q(arrange::cellStatusText(c, *timeline, c.tracks[std::size_t(track)].id, std::size_t(section), workspace ? &overlay_ : nullptr));
    const QString row = track >= 0 ? q(c.tracks[std::size_t(track)].name) : track == -1 ? tr("Harmony") : tr("New tracks");
    const QString col = section >= 0 ? q(c.sections[std::size_t(section)].label) : tr("outside sections");
    const QString work = !workspace ? QString::fromLatin1(arrange::kNoOverlayText)
                         : cell     ? q(overlay_.cellText(*cell))
                                    : QString::fromLatin1(arrange::kNoWorkText);
    return tr("%1, %2: %3").arg(row, col, work);
}

int AgentOverlayPanel::rowCount() const { return grid_->rowCount(); }
int AgentOverlayPanel::columnCount() const { return grid_->columnCount(); }
QString AgentOverlayPanel::cellText(int row, int column) const {
    auto* it = grid_->item(row, column);
    return it ? it->text() : QString();
}

void AgentOverlayPanel::showCell(int row, int column) {
    detail_->clear();
    if (row < 0 || column < 0 || row >= int(rowTrack_.size()) || column >= int(colSection_.size())) return;
    const auto* cell = overlay_.cellAt(rowTrack_[std::size_t(row)], colSection_[std::size_t(column)]);
    if (!cell) {
        detail_->addItem(tr("No stored AI work touches this cell."));
        return;
    }
    for (auto i : cell->items) {
        const auto& it = overlay_.items[i];
        QString line = tr("%1 %2 - role %3, status %4").arg(q(std::string(arrange::overlayItemKindName(it.kind))), q(it.id), q(it.role), q(it.status));
        if (it.revision) line += tr(", candidate revision %1").arg(q(it.revision->str()));
        if (!it.branch.empty()) line += tr(", branch %1").arg(q(it.branch));
        if (it.kind != arrange::OverlayItemKind::Task) line += tr(", notes +%1 -%2 ~%3").arg(it.added).arg(it.removed).arg(it.changed);
        if (it.stale) line += q(std::string(tl::kOlderVersionWords));
        detail_->addItem(line);
    }
}

QStringList AgentOverlayPanel::selectCell(int row, int column) {
    grid_->setCurrentCell(row, column);
    showCell(row, column);
    QStringList ids;
    const auto* cell = (row >= 0 && column >= 0 && row < int(rowTrack_.size()) && column < int(colSection_.size()))
                           ? overlay_.cellAt(rowTrack_[std::size_t(row)], colSection_[std::size_t(column)])
                           : nullptr;
    if (!cell) return ids;
    for (auto i : cell->items) {
        const auto& it = overlay_.items[i];
        if (it.kind == arrange::OverlayItemKind::Task) ids << q(it.id);
        else if (it.kind == arrange::OverlayItemKind::Proposal) ids << QStringLiteral("proposal:") + q(it.id);
        if (it.revision) ids << QStringLiteral("revision:") + q(it.revision->str());
        if (!it.branch.empty()) ids << QStringLiteral("branch:") + q(it.branch);
    }
    return ids;
}

QStringList AgentOverlayPanel::detailLines() const {
    QStringList out;
    for (int i = 0; i < detail_->count(); ++i) out << detail_->item(i)->text();
    return out;
}

QString AgentOverlayPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
