// MG-3590 studio candidate list over CandidateFlow.
#include "candidate_flow_panel.h"
#include "candidate_edit_window.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include <map>

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
constexpr int kIdRole = Qt::UserRole + 1;
constexpr int kDamagedRole = Qt::UserRole + 2;  // MG-4186: the row is a damaged kept record

QString trackName(const Composition& c, StableId noteId) {
    for (const auto& t : c.tracks)
        for (const auto& n : t.notes)
            if (n.id == noteId) return q(t.name);
    return QObject::tr("track");
}
}  // namespace

CandidateFlowPanel::CandidateFlowPanel(ws::WorkspaceService& song, std::string branch, QWidget* parent)
    : QWidget(parent), song_(&song), branch_(std::move(branch)) {
    setObjectName("candidateFlowPanel");
    setAccessibleName(tr("Kept candidates"));
    auto* root = new QVBoxLayout(this);
    table_ = new QTableWidget(0, 5, this);
    table_->setObjectName("candidateFlowTable");
    table_->setAccessibleName(tr("Kept candidates"));
    table_->setAccessibleDescription(tr("Each row is a candidate: id, source, tool, scope and state in words"));
    table_->setHorizontalHeaderLabels({tr("Candidate"), tr("Source"), tr("Tool"), tr("Scope"), tr("State")});
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->horizontalHeader()->setStretchLastSection(true);
    root->addWidget(table_);
    preview_ = new QLabel(this);
    preview_->setObjectName("candidateFlowPreview");
    preview_->setAccessibleDescription(tr("What Apply changes"));
    preview_->setWordWrap(true);
    root->addWidget(preview_);
    auto* row = new QHBoxLayout();
    apply_ = new QPushButton(tr("&Apply..."), this);
    confirm_ = new QPushButton(tr("&Confirm apply"), this);
    discard_ = new QPushButton(tr("&Discard"), this);
    undo_ = new QPushButton(tr("&Undo apply"), this);
    apply_->setAccessibleName(tr("Apply the selected candidate (shows the changes first)"));
    confirm_->setAccessibleName(tr("Confirm applying the shown candidate"));
    discard_->setAccessibleName(tr("Discard the selected candidate"));
    undo_->setAccessibleName(tr("Undo the selected applied candidate"));
    edit_ = new QPushButton(tr("Edit as ch&ild..."), this);  // MG-4145; I: E is the Edit menu's letter, which the window takes back
    edit_->setAccessibleName(tr("Edit the selected candidate as a child in a window of its own"));
    for (auto* b : {apply_, confirm_, discard_, undo_, edit_}) row->addWidget(b);
    confirm_->setEnabled(false);
    root->addLayout(row);
    status_ = new QLabel(this);
    status_->setObjectName("candidateFlowStatus");
    status_->setAccessibleDescription(tr("Candidate status"));
    root->addWidget(status_);
    connect(apply_, &QPushButton::clicked, this, [this] { (void)requestApply(); });
    connect(confirm_, &QPushButton::clicked, this, [this] { (void)confirmApply(); });
    connect(discard_, &QPushButton::clicked, this, [this] { (void)discardSelected(); });
    connect(undo_, &QPushButton::clicked, this, [this] { (void)undoSelected(); });
    connect(edit_, &QPushButton::clicked, this, [this] { (void)editSelectedAsChild(); });
    connect(table_, &QTableWidget::itemSelectionChanged, this, [this] {
        pending_.clear();
        preview_->clear();
        confirm_->setEnabled(false);
        followSelection();
    });
    (void)refresh();
}

void CandidateFlowPanel::setBranch(std::string branch) {
    if (branch.empty() || branch == branch_) return;
    branch_ = std::move(branch);
    flow_.reset();  // editFlow_ holds on to it while its window is open
    if (editWindow_ && editBranch_ == branch_) flow_ = editFlow_;  // back on that branch: one list again
    table_->setRowCount(0);
    pending_.clear();
    preview_->clear();
    confirm_->setEnabled(false);
    (void)refresh();
}

bool CandidateFlowPanel::refresh() {
    if (!flow_) {
        auto f = orch::CandidateFlow::open(*song_, branch_);
        if (!f.ok()) {
            status_->setText(tr("Candidates could not be read: %1").arg(q(f.error().message)));
            return false;
        }
        flow_ = std::make_shared<orch::CandidateFlow>(std::move(f).take());
    } else if (const auto st = flow_->reload(); !st.ok()) {
        status_->setText(tr("Candidates could not be read: %1").arg(q(st.error().message)));
        return false;
    }
    refill();
    return true;
}

void CandidateFlowPanel::refill() {
    const QString keep = selected() ? q(selected()->record.id) : QString();
    table_->setRowCount(0);
    const auto all = flow_->list();
    for (const auto& c : all) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        const QStringList cells{q(c.record.id.substr(0, 12)), q(orch::candidateSourceName(c.source)), q(c.record.details.tool),
                                q(edit::regenScopeText(c.record.scope)), q(orch::candidateStateName(c.state))};
        for (int k = 0; k < cells.size(); ++k) {
            auto* item = new QTableWidgetItem(cells[k]);
            item->setData(kIdRole, q(c.record.id));
            if (!c.record.details.parentIds.empty()) {  // MG-4145: a child names its parent
                const int parentNumber = flow_->keptNumber(c.record.details.parentIds.front());
                item->setToolTip(parentNumber > 0 ? tr("child of kept candidate %1").arg(parentNumber)
                                                  : tr("child of %1").arg(q(c.record.details.parentIds.front().substr(0, 12))));
            }
            table_->setItem(r, k, item);
        }
        if (q(c.record.id) == keep) table_->selectRow(r);
    }
    // MG-4186: each damaged kept record as its own row after the readable ones, in number order; it cannot be used.
    for (const auto& d : flow_->damaged()) {
        const int r = table_->rowCount();
        table_->insertRow(r);
        const QStringList cells{tr("kept candidate %1").arg(d.number), QStringLiteral("-"), QStringLiteral("-"), q(d.code), tr("damaged")};
        for (int k = 0; k < cells.size(); ++k) {
            auto* item = new QTableWidgetItem(cells[k]);
            item->setData(kIdRole, q(d.id));
            item->setData(kDamagedRole, true);
            item->setToolTip(damageText(d));
            table_->setItem(r, k, item);
        }
    }
    QString text = all.empty() ? tr("No candidates are kept for this branch.") : tr("%n candidate(s) kept.", nullptr, static_cast<int>(all.size()));
    if (!flow_->damaged().empty())
        text += QLatin1Char(' ') + tr("%n kept candidate(s) cannot be read; they stay stored and cannot be applied.", nullptr,
                                      static_cast<int>(flow_->damaged().size()));
    status_->setText(text);
    followSelection();
}

int CandidateFlowPanel::damagedCount() const { return flow_ ? static_cast<int>(flow_->damaged().size()) : 0; }

QString CandidateFlowPanel::damageText(const orch::DamagedCandidate& d) const {
    return tr("Kept candidate %1 cannot be read (%2): %3.").arg(d.number).arg(q(d.code), q(d.reason));
}

const orch::DamagedCandidate* CandidateFlowPanel::selectedDamaged() const {
    if (!flow_ || !table_->selectionModel()) return nullptr;
    const auto rows = table_->selectionModel()->selectedRows();
    if (rows.isEmpty()) return nullptr;
    auto* it = table_->item(rows.front().row(), 0);
    if (!it || !it->data(kDamagedRole).toBool()) return nullptr;
    for (const auto& d : flow_->damaged())
        if (q(d.id) == it->data(kIdRole).toString()) return &d;
    return nullptr;
}

void CandidateFlowPanel::followSelection() {
    const auto* d = selectedDamaged();
    for (auto* b : {apply_, discard_, undo_}) b->setEnabled(!d);
    if (d) {
        confirm_->setEnabled(false);
        status_->setText(damageText(*d));
    }
    const QString refusal = editRefusal();  // MG-4145
    edit_->setEnabled(refusal.isEmpty());
    edit_->setToolTip(refusal.isEmpty() ? tr("Open the candidate's notes in a window and keep your edit as its child") : refusal);
}

QString CandidateFlowPanel::editRefusal() const {
    if (const auto* d = selectedDamaged()) return damageText(*d);
    const auto* c = selected();
    if (!c) return tr("Select a kept candidate first.");
    if (c->legacy) return tr("This is an older candidate record; it is listed only.");
    if (song_->readOnly()) return tr("The song is open read-only; nothing can be kept.");
    if (!flow_->resultOf(c->record.id)) return tr("The candidate's notes cannot be read.");
    return {};
}

bool CandidateFlowPanel::editSelectedAsChild() {
    if (const QString refusal = editRefusal(); !refusal.isEmpty()) {
        status_->setText(refusal);
        return false;
    }
    const auto* c = selected();
    if (editWindow_) {
        if (editWindow_->parentId() == c->record.id && editBranch_ == branch_) {
            editWindow_->show();
            editWindow_->raise();
            editWindow_->activateWindow();
            return true;
        }
        const int open = editFlow_->keptNumber(editWindow_->parentId());
        status_->setText(tr("The edit window of kept candidate %1 is open; keep or close it first.").arg(open));
        return false;
    }
    auto* w = new CandidateEditWindow(*flow_, c->record.id, flow_->keptNumber(c->record.id), this);
    w->setAttribute(Qt::WA_DeleteOnClose);
    connect(w, &CandidateEditWindow::childKept, this, [this](const QString&) { (void)refresh(); });
    editFlow_ = flow_;
    editBranch_ = branch_;
    editWindow_ = w;
    w->show();
    return true;
}

int CandidateFlowPanel::rowCount() const { return table_->rowCount(); }

QString CandidateFlowPanel::rowText(int row) const {
    QStringList parts;
    for (int k = 0; k < table_->columnCount(); ++k)
        if (auto* it = table_->item(row, k)) parts << it->text();
    return parts.join(", ");
}

QString CandidateFlowPanel::idAt(int row) const {
    auto* it = table_->item(row, 0);
    return it ? it->data(kIdRole).toString() : QString();
}

void CandidateFlowPanel::selectRow(int row) { table_->selectRow(row); }
QString CandidateFlowPanel::statusText() const { return status_->text(); }
QString CandidateFlowPanel::previewText() const { return preview_->text(); }

const orch::FlowCandidate* CandidateFlowPanel::selected() const {
    if (!flow_) return nullptr;
    const auto rows = table_->selectionModel() ? table_->selectionModel()->selectedRows() : QModelIndexList{};
    if (rows.isEmpty()) return nullptr;
    return flow_->find(idAt(rows.front().row()).toStdString());
}

bool CandidateFlowPanel::requestApply() {
    if (const auto* d = selectedDamaged()) {  // MG-4186
        status_->setText(damageText(*d));
        return false;
    }
    const auto* c = selected();
    if (!c) {
        status_->setText(tr("Select a candidate first."));
        return false;
    }
    if (c->state != orch::CandidateState::Open) {
        status_->setText(tr("This candidate is %1 and cannot be applied.").arg(q(orch::candidateStateName(c->state))));
        return false;
    }
    const Composition* base = flow_->baseOf(c->record.id);
    const Composition* result = flow_->resultOf(c->record.id);
    std::map<QString, std::pair<int, int>> perTrack;
    for (StableId id : c->record.added) ++perTrack[result ? trackName(*result, id) : tr("track")].first;
    for (StableId id : c->record.removed) ++perTrack[base ? trackName(*base, id) : tr("track")].second;
    QStringList lines;
    lines << tr("Apply candidate %1 (%2, %3):").arg(q(c->record.id.substr(0, 12)), q(orch::candidateSourceName(c->source)), q(c->record.details.tool));
    for (const auto& [track, counts] : perTrack) lines << tr("%1: %2 notes added, %3 removed").arg(track).arg(counts.first).arg(counts.second);
    // MG-4133: a candidate may change controllers, bends or other parts and no note; say what it changes
    if (base && result) lines << tr("Changes: %1").arg(q(edit::songChangeText(edit::songChanges(*base, *result))));
    if (!c->note.empty()) lines << q(c->note);
    lines << tr("Nothing changes until you confirm.");
    preview_->setText(lines.join("\n"));
    pending_ = q(c->record.id);
    confirm_->setEnabled(true);
    return true;
}

// MG-4132: an edit made just before the click is stored first, so Apply and Undo judge the song with it; a later change
// is then refused with its reason instead of being written over and discarded by the autosave.
bool CandidateFlowPanel::editsStored() {
    const QString why = beforeWrite_ ? beforeWrite_() : QString();
    if (why.isEmpty()) return true;
    status_->setText(tr("%1 Nothing was changed.").arg(why));
    return false;
}

bool CandidateFlowPanel::confirmApply() {
    if (pending_.isEmpty()) return false;
    if (!editsStored()) return false;
    const std::string id = pending_.toStdString();
    pending_.clear();
    confirm_->setEnabled(false);
    auto r = flow_->apply(id, ws::Actor::user(), "apply candidate");
    report(r.ok() ? okStatus() : Status(r.error()), tr("Candidate applied."));
    if (r.ok()) emit songChanged();
    return r.ok();
}

bool CandidateFlowPanel::discardSelected() {
    if (const auto* d = selectedDamaged()) {  // MG-4186
        status_->setText(damageText(*d));
        return false;
    }
    const auto* c = selected();
    if (!c) return false;
    const auto st = flow_->discard(c->record.id);
    report(st, tr("Candidate discarded."));
    return st.ok();
}

bool CandidateFlowPanel::undoSelected() {
    const auto* c = selected();
    if (!c) return false;
    const std::string id = c->record.id;  // storing the edits may refresh the list
    if (!editsStored()) return false;
    auto r = flow_->undo(id, ws::Actor::user());
    report(r.ok() ? okStatus() : Status(r.error()), tr("Apply undone; the song is back to the version before it."));
    if (r.ok()) emit songChanged();
    return r.ok();
}

void CandidateFlowPanel::report(const Status& st, const QString& done) {
    preview_->clear();
    refill();
    status_->setText(st.ok() ? done : tr("Refused (%1): %2").arg(q(st.error().code), q(st.error().message)));
}

}  // namespace mg::gui
