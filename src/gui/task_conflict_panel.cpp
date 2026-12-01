// MG-474 task conflict panel.
#include "task_conflict_panel.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QTableWidget* makeTable(QWidget* parent, const QString& spoken, const QStringList& headers) {
    auto* t = new QTableWidget(0, headers.size(), parent);
    t->setAccessibleName(spoken);
    t->setHorizontalHeaderLabels(headers);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setTabKeyNavigation(false);
    t->horizontalHeader()->setStretchLastSection(true);
    return t;
}
}  // namespace

TaskConflictPanel::TaskConflictPanel(ws::WorkspaceService& song, orch::SessionService& sessions, ws::IdGenerator& ids, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions), actions_(song, sessions, ids) {
    setObjectName("taskConflictPanel");
    setAccessibleName(tr("Task conflicts"));
    auto* root = new QVBoxLayout(this);
    overlaps_ = makeTable(this, tr("Tasks that can run independently with overlapping scopes"),
                          {tr("Task A"), tr("Task B"), tr("Shared bars"), tr("Shared tracks")});
    overlaps_->setObjectName("taskConflictOverlaps");
    root->addWidget(overlaps_, 1);
    conflicts_ = makeTable(this, tr("Pending proposals that change the same music"),
                           {tr("Proposal A"), tr("Proposal B"), tr("Both change")});
    conflicts_->setObjectName("taskConflictProposals");
    root->addWidget(conflicts_, 1);
    auto* row = new QHBoxLayout();
    auto button = [&](const QString& text, const QString& spoken) {
        auto* b = new QPushButton(text, this);
        b->setAccessibleName(spoken);
        b->setEnabled(false);
        row->addWidget(b);
        return b;
    };
    compare_ = button(tr("&Compare"), tr("Compare the two proposals; stores nothing"));
    compare_->setObjectName("taskConflictCompare");
    rebaseA_ = button(tr("Rebase &A"), tr("Rebase proposal A onto the current version"));
    rebaseA_->setObjectName("taskConflictRebaseA");
    rebaseB_ = button(tr("Rebase &B"), tr("Rebase proposal B onto the current version"));
    rebaseB_->setObjectName("taskConflictRebaseB");
    rejectA_ = button(tr("Re&ject A"), tr("Reject proposal A"));
    rejectA_->setObjectName("taskConflictRejectA");
    rejectB_ = button(tr("Reject B (&X)"), tr("Reject proposal B"));
    rejectB_->setObjectName("taskConflictRejectB");
    root->addLayout(row);
    result_ = new QPlainTextEdit(this);
    result_->setObjectName("taskConflictResult");
    result_->setAccessibleName(tr("Result of the last action"));
    result_->setReadOnly(true);
    result_->setTabChangesFocus(true);
    root->addWidget(result_, 1);
    text_ = new QPlainTextEdit(this);
    text_->setObjectName("taskConflictText");
    text_->setAccessibleName(tr("All conflicts as text"));
    text_->setReadOnly(true);
    text_->setTabChangesFocus(true);
    root->addWidget(text_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("taskConflictStatus");
    status_->setAccessibleDescription(tr("Task conflict status"));
    status_->setWordWrap(true);
    root->addWidget(status_);
    connect(conflicts_, &QTableWidget::currentCellChanged, this, [this](int, int, int, int) { updateButtons(); });
    connect(compare_, &QPushButton::clicked, this, [this] { compareSelected(); });
    connect(rebaseA_, &QPushButton::clicked, this, [this] { rebaseSelected(true); });
    connect(rebaseB_, &QPushButton::clicked, this, [this] { rebaseSelected(false); });
    connect(rejectA_, &QPushButton::clicked, this, [this] { rejectSelected(true, QString()); });
    connect(rejectB_, &QPushButton::clicked, this, [this] { rejectSelected(false, QString()); });
    exposeLabelTextTree(this);
    status_->setText(tr("No session selected."));
}

bool TaskConflictPanel::showSession(const QString& sessionId) {
    hasSession_ = false;
    view_ = {};
    overlaps_->setRowCount(0);
    conflicts_->setRowCount(0);
    auto id = ws::SessionId::parse(sessionId.toStdString());
    if (!id.ok()) {
        text_->clear();
        status_->setText(tr("The conflicts could not be read: %1").arg(q(id.error().message)));
        updateButtons();
        return false;
    }
    session_ = id.value();
    hasSession_ = true;
    refresh();
    return hasSession_;
}

void TaskConflictPanel::refresh() {
    overlaps_->setRowCount(0);
    conflicts_->setRowCount(0);
    auto v = orch::buildTaskConflictView(*song_, *sessions_, session_);
    if (!v.ok()) {
        hasSession_ = false;
        view_ = {};
        text_->clear();
        status_->setText(tr("The conflicts could not be read: %1").arg(q(v.error().message)));
        updateButtons();
        return;
    }
    view_ = std::move(v).take();
    for (const auto& o : view_.overlaps) {
        const int r = overlaps_->rowCount();
        overlaps_->insertRow(r);
        overlaps_->setItem(r, 0, new QTableWidgetItem(q(o.a)));
        overlaps_->setItem(r, 1, new QTableWidgetItem(q(o.b)));
        overlaps_->setItem(r, 2, new QTableWidgetItem(o.wholeSong ? tr("whole song") : tr("bars %1-%2").arg(o.fromBar).arg(o.toBar)));
        QStringList tracks;
        for (const auto& t : o.tracks) tracks << q(t);
        overlaps_->setItem(r, 3, new QTableWidgetItem(tracks.isEmpty() ? tr("every track") : tracks.join(", ")));
    }
    for (const auto& c : view_.conflicts) {
        const int r = conflicts_->rowCount();
        conflicts_->insertRow(r);
        conflicts_->setItem(r, 0, new QTableWidgetItem(q(c.a.taskKey + " (" + c.a.role + ")")));
        conflicts_->setItem(r, 1, new QTableWidgetItem(q(c.b.taskKey + " (" + c.b.role + ")")));
        QStringList ov;
        for (const auto& o : c.overlap) ov << q(o);
        conflicts_->setItem(r, 2, new QTableWidgetItem(ov.join(", ")));
    }
    text_->setPlainText(q(view_.text()));
    QString s = tr("%1 overlapping scope(s), %2 conflicting proposal pair(s), %3 recorded conflict(s). Choose compare, rebase or reject; "
                   "nothing is merged automatically.")
                    .arg(view_.overlaps.size())
                    .arg(view_.conflicts.size())
                    .arg(view_.recorded.size());
    if (!view_.notes.empty()) s += " " + tr("%1 record(s) could not be read; see the text.").arg(view_.notes.size());
    status_->setText(s);
    updateButtons();
}

void TaskConflictPanel::updateButtons() {
    const int r = conflicts_->currentRow();
    const bool on = hasSession_ && r >= 0 && r < static_cast<int>(view_.conflicts.size());
    const bool write = on && !song_->readOnly();
    compare_->setEnabled(on);
    rebaseA_->setEnabled(write);
    rebaseB_->setEnabled(write);
    rejectA_->setEnabled(write);
    rejectB_->setEnabled(write);
}

bool TaskConflictPanel::selectConflict(int row) {
    if (row < 0 || row >= conflicts_->rowCount()) return false;
    conflicts_->setCurrentCell(row, 0);
    updateButtons();
    return true;
}

bool TaskConflictPanel::compareSelected() {
    const int r = conflicts_->currentRow();
    if (r < 0 || r >= static_cast<int>(view_.conflicts.size())) return false;
    const auto& c = view_.conflicts[static_cast<std::size_t>(r)];
    auto cmp = actions_.compare(c.a.record, c.b.record);
    if (!cmp.ok()) {
        result_->setPlainText(tr("Compare failed: %1").arg(q(cmp.error().message)));
        return false;
    }
    result_->setPlainText(tr("A = %1, B = %2. Nothing was stored.\n").arg(q(c.a.taskKey), q(c.b.taskKey)) + q(cmp.value().text()));
    return true;
}

bool TaskConflictPanel::rebaseSelected(bool sideA) {
    const int r = conflicts_->currentRow();
    if (r < 0 || r >= static_cast<int>(view_.conflicts.size())) return false;
    const auto& side = sideA ? view_.conflicts[static_cast<std::size_t>(r)].a : view_.conflicts[static_cast<std::size_t>(r)].b;
    const std::string key = side.taskKey;
    auto out = actions_.rebase(session_, side.record);
    if (!out.ok()) {
        result_->setPlainText(tr("Rebase refused: %1").arg(q(out.error().message)));
        return false;
    }
    QString t = tr("Rebase of the proposal of %1: %2.").arg(q(key), q(std::string(orch::rebaseKindName(out.value().kind))));
    for (const auto& x : out.value().reasons) t += " " + q(x.kind + " " + x.detail);
    refresh();
    result_->setPlainText(t);
    return true;
}

bool TaskConflictPanel::rejectSelected(bool sideA, const QString& rationale) {
    const int r = conflicts_->currentRow();
    if (r < 0 || r >= static_cast<int>(view_.conflicts.size())) return false;
    const auto& side = sideA ? view_.conflicts[static_cast<std::size_t>(r)].a : view_.conflicts[static_cast<std::size_t>(r)].b;
    const std::string key = side.taskKey;
    auto d = actions_.reject(session_, side.record, orch::TaskActor::user(), rationale.toStdString());
    if (!d.ok()) {
        result_->setPlainText(tr("Reject refused: %1").arg(q(d.error().message)));
        return false;
    }
    refresh();
    result_->setPlainText(tr("The proposal of %1 was rejected; the decision is recorded.").arg(q(key)));
    return true;
}

int TaskConflictPanel::overlapRows() const { return overlaps_->rowCount(); }
int TaskConflictPanel::conflictRows() const { return conflicts_->rowCount(); }
QString TaskConflictPanel::overlapCell(int row, int column) const {
    const auto* it = overlaps_->item(row, column);
    return it ? it->text() : QString();
}
QString TaskConflictPanel::conflictCell(int row, int column) const {
    const auto* it = conflicts_->item(row, column);
    return it ? it->text() : QString();
}
QString TaskConflictPanel::resultText() const { return result_->toPlainText(); }
QString TaskConflictPanel::viewText() const { return text_->toPlainText(); }
QString TaskConflictPanel::statusText() const { return status_->text(); }

}  // namespace mg::gui
