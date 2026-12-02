// MG-497 candidate browser panel.
#include "candidate_browser_panel.h"

#include <QComboBox>
#include <QEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"
#include "midigenesis/workspace/utc_time.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
constexpr int kHashRole = Qt::UserRole + 1;

QComboBox* makeCombo(QWidget* parent, const QString& name) {
    auto* c = new QComboBox(parent);
    c->setAccessibleName(name);
    return c;
}

void fillCombo(QComboBox* c, const std::vector<std::string>& values, const QString& keep) {
    c->clear();
    c->addItem(QObject::tr("Any"), QString());
    for (const auto& v : values) c->addItem(q(v), q(v));
    const int i = c->findData(keep);
    c->setCurrentIndex(i < 0 ? 0 : i);
}

std::optional<std::string> chosen(const QComboBox* c) {
    const QString v = c->currentData().toString();
    if (v.isEmpty()) return std::nullopt;
    return v.toStdString();
}
}  // namespace

CandidateBrowserPanel::CandidateBrowserPanel(ws::WorkspaceService& song, orch::SessionService& sessions, QWidget* parent)
    : QWidget(parent), song_(&song), sessions_(&sessions) {
    setObjectName("candidateBrowserPanel");
    setAccessibleName(tr("Candidate browser"));
    auto* root = new QVBoxLayout(this);
    auto* form = new QFormLayout();
    task_ = makeCombo(this, tr("Filter by task"));
    branch_ = makeCombo(this, tr("Filter by branch"));
    section_ = makeCombo(this, tr("Filter by section"));
    provider_ = makeCombo(this, tr("Filter by provider profile"));
    status_ = makeCombo(this, tr("Filter by status"));
    task_->setObjectName("candidateBrowserTask");
    branch_->setObjectName("candidateBrowserBranch");
    section_->setObjectName("candidateBrowserSection");
    provider_->setObjectName("candidateBrowserProvider");
    status_->setObjectName("candidateBrowserStatus");
    form->addRow(tr("Tas&k"), task_);
    form->addRow(tr("&Branch"), branch_);
    form->addRow(tr("Se&ction"), section_);
    form->addRow(tr("&Provider"), provider_);
    form->addRow(tr("St&atus"), status_);
    root->addLayout(form);
    table_ = new QTableWidget(0, 9, this);
    table_->setObjectName("candidateBrowserTable");
    table_->setAccessibleName(tr("Stored candidates"));
    table_->setHorizontalHeaderLabels({tr("Status"), tr("Task"), tr("Section"), tr("Branch"), tr("Role"), tr("Provider"), tr("Model"), tr("Changes"), tr("Stored (UTC)")});
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);
    table_->setSelectionMode(QAbstractItemView::SingleSelection);
    table_->setTabKeyNavigation(false);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->installEventFilter(this);
    root->addWidget(table_, 1);
    auto* buttons = new QHBoxLayout();
    open_ = new QPushButton(tr("&Open detail"), this);
    open_->setObjectName("candidateBrowserOpen");
    open_->setAccessibleDescription(tr("Show the proposal detail of the selected candidate"));
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName("candidateBrowserRefresh");
    refresh_->setAccessibleDescription(tr("Read the stored candidates again"));
    buttons->addWidget(open_);
    buttons->addWidget(refresh_);
    buttons->addStretch(1);
    root->addLayout(buttons);
    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName("candidateBrowserStatusText");
    statusLabel_->setAccessibleDescription(tr("Candidate browser status"));
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);
    for (auto* c : {task_, branch_, section_, provider_, status_})
        connect(c, &QComboBox::currentIndexChanged, this, [this] {
            if (!filling_) applyFilter();
        });
    connect(open_, &QPushButton::clicked, this, &CandidateBrowserPanel::chooseCurrent);
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    connect(table_, &QTableWidget::cellDoubleClicked, this, [this](int, int) { chooseCurrent(); });
    exposeLabelTextTree(this);
    refresh();
}

bool CandidateBrowserPanel::refresh() {
    auto b = orch::browseCandidates(*song_, *sessions_);
    if (!b.ok()) {
        all_ = {};
        shown_ = {};
        table_->setRowCount(0);
        statusLabel_->setText(tr("The stored candidates could not be read: %1 (%2). Nothing was changed.").arg(q(b.error().message), q(b.error().code)));
        return false;
    }
    all_ = std::move(b).take();
    refill();
    applyFilter();
    return true;
}

void CandidateBrowserPanel::refill() {
    filling_ = true;
    const auto f = all_.facets();
    fillCombo(task_, f.tasks, task_->currentData().toString());
    for (int i = 1; i < task_->count(); ++i) {
        // Name tasks by plan key where known (the value stays the task id).
        for (const auto& r : all_.rows)
            if (q(r.task.str()) == task_->itemData(i).toString() && !r.taskKey.empty()) {
                task_->setItemText(i, q(r.taskKey) + " (" + q(r.branch) + ")");
                break;
            }
    }
    fillCombo(branch_, f.branches, branch_->currentData().toString());
    fillCombo(section_, f.sections, section_->currentData().toString());
    fillCombo(provider_, f.providers, provider_->currentData().toString());
    std::vector<std::string> st;
    for (auto s : f.statuses) st.emplace_back(orch::candidateStatusName(s));
    fillCombo(status_, st, status_->currentData().toString());
    filling_ = false;
}

orch::CandidateFilter CandidateBrowserPanel::filter() const {
    orch::CandidateFilter f;
    f.task = chosen(task_);
    f.branch = chosen(branch_);
    f.section = chosen(section_);
    f.provider = chosen(provider_);
    if (auto s = chosen(status_)) f.status = orch::candidateStatusFromName(*s);
    return f;
}

void CandidateBrowserPanel::setFilter(const orch::CandidateFilter& f) {
    filling_ = true;
    auto pick = [](QComboBox* c, const std::optional<std::string>& v) {
        const int i = v ? c->findData(q(*v)) : 0;
        c->setCurrentIndex(i < 0 ? 0 : i);
    };
    pick(task_, f.task);
    pick(branch_, f.branch);
    pick(section_, f.section);
    pick(provider_, f.provider);
    pick(status_, f.status ? std::optional<std::string>(std::string(orch::candidateStatusName(*f.status))) : std::nullopt);
    filling_ = false;
    applyFilter();
}

void CandidateBrowserPanel::applyFilter() {
    shown_ = orch::filterCandidates(all_, filter());
    table_->setRowCount(0);
    for (const auto& r : shown_.rows) {
        const int i = table_->rowCount();
        table_->insertRow(i);
        const QString text = q(r.text());
        const QStringList cells = {q(std::string(orch::candidateStatusName(r.status))),
                                   r.taskKey.empty() ? tr("%1 (no session)").arg(q(r.task.str())) : q(r.taskKey),
                                   q(r.section),
                                   q(r.branch),
                                   q(r.role),
                                   q(r.providerProfile) + (r.mock ? tr(" (mock)") : QString()),
                                   r.model.empty() ? tr("none recorded") : q(r.model),
                                   tr("+%1 -%2 ~%3").arg(r.added).arg(r.removed).arg(r.modified),
                                   q(ws::formatUtc(r.createdAt))};
        for (int c = 0; c < cells.size(); ++c) {
            auto* item = new QTableWidgetItem(cells[c]);
            item->setData(kHashRole, q(r.candidate));
            item->setToolTip(text);
            item->setData(Qt::AccessibleTextRole, text);
            table_->setItem(i, c, item);
        }
    }
    if (table_->rowCount() > 0) table_->selectRow(0);
    open_->setEnabled(table_->rowCount() > 0);
    if (all_.rows.empty()) statusLabel_->setText(tr("No candidates are stored for this song."));
    else if (shown_.rows.empty()) statusLabel_->setText(tr("No candidate matches the chosen filters (%1 stored). Nothing was changed.").arg(all_.rows.size()));
    else statusLabel_->setText(tr("Showing %1 of %2 stored candidate(s). Browsing never changes the song.").arg(shown_.rows.size()).arg(all_.rows.size()));
    for (const auto& n : all_.notes) statusLabel_->setText(statusLabel_->text() + "\n" + tr("Note: %1").arg(q(n)));
}

void CandidateBrowserPanel::chooseCurrent() {
    const int r = table_->currentRow();
    if (r < 0 || r >= table_->rowCount()) return;
    emit candidateChosen(recordHashAt(r));
}

bool CandidateBrowserPanel::eventFilter(QObject* watched, QEvent* event) {
    if (watched == table_ && event->type() == QEvent::KeyPress) {
        auto* k = static_cast<QKeyEvent*>(event);
        if (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter) {
            chooseCurrent();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

int CandidateBrowserPanel::rowCount() const { return table_->rowCount(); }
QString CandidateBrowserPanel::rowText(int row) const {
    auto* it = table_->item(row, 0);
    return it ? it->data(Qt::AccessibleTextRole).toString() : QString();
}
QString CandidateBrowserPanel::recordHashAt(int row) const {
    auto* it = table_->item(row, 0);
    return it ? it->data(kHashRole).toString() : QString();
}
QString CandidateBrowserPanel::statusText() const { return statusLabel_->text(); }

}  // namespace mg::gui
