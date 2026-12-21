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
#include <QShortcut>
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
    tag_ = makeCombo(this, tr("Filter by tag"));
    tag_->setObjectName("candidateBrowserTag");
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
    form->addRow(tr("&Tag"), tag_);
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
    // MG-1456: the empty state's generation action and the diverse archive view.
    generate_ = new QPushButton(tr("Generate candidates for the selection (Alt+G)"), this);
    generate_->setObjectName("candidateBrowserGenerate");
    generate_->setAccessibleName(tr("Generate candidates for the selection"));
    root->addWidget(generate_);
    auto* archiveLabel = new QLabel(tr("Diverse archive (in the archive's own order)"), this);
    root->addWidget(archiveLabel);
    archive_ = new QTableWidget(0, 4, this);
    archive_->setObjectName("candidateBrowserArchive");
    archive_->setAccessibleName(tr("Diverse archive"));
    archive_->setHorizontalHeaderLabels({tr("Place"), tr("Kept as"), tr("Version"), tr("Similarity to earlier")});
    archive_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    archive_->setSelectionBehavior(QAbstractItemView::SelectRows);
    archive_->setSelectionMode(QAbstractItemView::SingleSelection);
    archive_->setTabKeyNavigation(false);
    archive_->horizontalHeader()->setStretchLastSection(true);
    archiveLabel->setBuddy(archive_);
    root->addWidget(archive_);
    audition_ = new QPushButton(tr("Audition (Alt+L)"), this);
    audition_->setObjectName("candidateBrowserAudition");
    audition_->setAccessibleName(tr("Audition the selected archive song"));
    audition_->setEnabled(false);
    root->addWidget(audition_);
    for (const auto& [b, k] : std::initializer_list<std::pair<QPushButton*, QKeySequence>>{{generate_, QKeySequence(Qt::ALT | Qt::Key_G)},
                                                                                         {audition_, QKeySequence(Qt::ALT | Qt::Key_L)}}) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        QPushButton* button = b;
        connect(sc, &QShortcut::activated, button, [button] { if (button->isEnabled()) button->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(generate_, &QPushButton::clicked, this, [this] { generateForSelection(); });
    connect(audition_, &QPushButton::clicked, this, [this] { auditionArchive(archive_->currentRow()); });
    statusLabel_ = new QLabel(this);
    statusLabel_->setObjectName("candidateBrowserStatusText");
    statusLabel_->setAccessibleDescription(tr("Candidate browser status"));
    statusLabel_->setWordWrap(true);
    root->addWidget(statusLabel_);
    for (auto* c : {task_, branch_, section_, provider_, status_, tag_})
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
    fillCombo(tag_, f.tags, tag_->currentData().toString());
    filling_ = false;
}

orch::CandidateFilter CandidateBrowserPanel::filter() const {
    orch::CandidateFilter f;
    f.task = chosen(task_);
    f.branch = chosen(branch_);
    f.section = chosen(section_);
    f.provider = chosen(provider_);
    f.tag = chosen(tag_);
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
    pick(tag_, f.tag);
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
    updateGenerate();
}

void CandidateBrowserPanel::updateGenerate() {
    const bool empty = all_.rows.empty();
    generate_->setVisible(empty);
    generate_->setEnabled(empty);
    generate_->setToolTip(tr("Ask for candidates for %1").arg(selectionText()));
    if (empty) statusLabel_->setText(tr("No candidates are stored for this song. Generate candidates for %1 to start.").arg(selectionText()));
}

QString CandidateBrowserPanel::selectionText() const {
    if (selTracks_.isEmpty() && selFrom_ == 0 && selTo_ == 0) return tr("the whole song");
    QString t = selTracks_.isEmpty() ? tr("every track") : tr("track(s) %1").arg(selTracks_.join(", "));
    if (selFrom_ > 0) t += tr(", bars %1-%2").arg(selFrom_).arg(selTo_);
    return t;
}

void CandidateBrowserPanel::setSelection(const QStringList& tracks, int fromBar, int toBar) {
    selTracks_ = tracks;
    selFrom_ = fromBar > 0 && toBar >= fromBar ? fromBar : 0;
    selTo_ = selFrom_ > 0 ? toBar : 0;
    updateGenerate();
}

bool CandidateBrowserPanel::generateForSelection() {
    if (!all_.rows.empty()) return false;
    statusLabel_->setText(tr("Asked to generate candidates for %1. Nothing was changed yet.").arg(selectionText()));
    emit generationRequested(selTracks_, selFrom_, selTo_);
    return true;
}

void CandidateBrowserPanel::setArchive(const orch::ArchiveReport& report) {
    archive_->setRowCount(0);
    archiveRevisions_.clear();
    archiveTexts_.clear();
    archiveReadable_.clear();
    int place = 0;
    for (const auto& e : report.entries) {
        ++place;
        const bool best = e.admitted == "best";
        auto snap = song_->snapshotAt(e.revision);
        const bool readable = snap.ok();
        const QString kept = best ? tr("best") : tr("kept for difference");
        const QString sim = best ? tr("none (first)") : QString::number(e.maxSimilarity, 'f', 3);
        QString text = tr("%1. %2, version %3, similarity to earlier %4").arg(place).arg(kept, q(e.revision), sim);
        if (!readable) text += tr(", cannot be read: %1").arg(q(snap.error().message));
        const int i = archive_->rowCount();
        archive_->insertRow(i);
        const QStringList cells = {QString::number(place), kept, q(e.revision.substr(0, 12)), sim};
        for (int c = 0; c < cells.size(); ++c) {
            auto* item = new QTableWidgetItem(cells[c]);
            item->setData(Qt::AccessibleTextRole, text);
            item->setToolTip(text);
            archive_->setItem(i, c, item);
        }
        archiveRevisions_ << q(e.revision);
        archiveTexts_ << text;
        archiveReadable_.push_back(readable);
    }
    if (archive_->rowCount() > 0) archive_->selectRow(0);
    audition_->setEnabled(archive_->rowCount() > 0);
}

int CandidateBrowserPanel::archiveRowCount() const { return archive_->rowCount(); }
QString CandidateBrowserPanel::archiveRowText(int row) const { return row >= 0 && row < archiveTexts_.size() ? archiveTexts_[row] : QString(); }
bool CandidateBrowserPanel::selectArchiveRow(int row) {
    if (row < 0 || row >= archive_->rowCount()) return false;
    archive_->selectRow(row);
    archive_->setCurrentCell(row, 0);
    return true;
}

bool CandidateBrowserPanel::auditionArchive(int row) {
    if (row < 0 || row >= archiveRevisions_.size()) {
        statusLabel_->setText(tr("Select an archive song to audition."));
        return false;
    }
    auto snap = song_->snapshotAt(archiveRevisions_[row].toStdString());
    if (!snap.ok()) {
        statusLabel_->setText(tr("Not auditioned: %1. Nothing was changed.").arg(q(snap.error().message)));
        return false;
    }
    statusLabel_->setText(tr("Auditioning archive place %1 (version %2). Nothing was changed.").arg(row + 1).arg(archiveRevisions_[row].left(12)));
    emit auditionRequested(archiveRevisions_[row]);
    return true;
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
