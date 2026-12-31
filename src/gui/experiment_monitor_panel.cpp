// MG-3635 (F26): Qt monitoring and revision review of MGChart experiments. See experiment_monitor_panel.h.
#include "experiment_monitor_panel.h"

#include <QComboBox>
#include <QDateTime>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QSplitter>
#include <QTabWidget>
#include <QTableWidget>
#include <QTextBrowser>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QtConcurrent/QtConcurrentRun>
#include <algorithm>
#include <map>

namespace mg::gui {
namespace {

QString q(const std::string& s) { return QString::fromStdString(s); }
QString num(const std::optional<double>& v) { return v ? QString::number(*v, 'f', 6) : QStringLiteral("unknown"); }

const char* kStates[] = {"all", "queued", "running", "paused", "completed", "retained", "failed"};

// One key on one widget runs one action (Return in the queue opens the run, Escape in the filter clears it);
// every other key keeps the widget's own behaviour.
class KeyHook : public QObject {
public:
    KeyHook(QObject* parent, std::vector<int> keys, std::function<void()> action)
        : QObject(parent), keys_(std::move(keys)), action_(std::move(action)) {}
    bool eventFilter(QObject* o, QEvent* e) override {
        if (e->type() == QEvent::KeyPress && static_cast<QKeyEvent*>(e)->modifiers() == Qt::NoModifier) {
            const int key = static_cast<QKeyEvent*>(e)->key();
            if (std::find(keys_.begin(), keys_.end(), key) != keys_.end()) {
                action_();
                return true;
            }
        }
        return QObject::eventFilter(o, e);
    }

private:
    std::vector<int> keys_;
    std::function<void()> action_;
};

}  // namespace

ExperimentMonitorPanel::ExperimentMonitorPanel(std::shared_ptr<monitor::MonitorSource> source, QWidget* parent)
    : QWidget(parent), source_(std::move(source)) {
    setObjectName(QStringLiteral("experimentMonitor"));
    setAccessibleName(tr("Experiment monitor"));
    confirm_ = [this](const QString& title, const QString& text) {
        return QMessageBox::question(this, title, text, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };

    filter_ = new QLineEdit(this);
    filter_->setObjectName(QStringLiteral("monitorFilter"));
    filter_->setPlaceholderText(tr("Filter by title, run or question"));
    filter_->setAccessibleName(tr("Filter runs"));
    filter_->setClearButtonEnabled(true);
    stateFilter_ = new QComboBox(this);
    stateFilter_->setObjectName(QStringLiteral("monitorStateFilter"));
    stateFilter_->setAccessibleName(tr("Run state"));
    for (const char* s : kStates) stateFilter_->addItem(QString::fromLatin1(s), QString::fromLatin1(s));
    refreshButton_ = new QPushButton(tr("&Refresh"), this);
    refreshButton_->setObjectName(QStringLiteral("monitorRefresh"));
    cancelButton_ = new QPushButton(tr("&Cancel run"), this);
    cancelButton_->setObjectName(QStringLiteral("monitorCancel"));
    cancelButton_->setAccessibleName(tr("Cancel the selected run"));
    rollbackButton_ = new QPushButton(tr("Roll &back selection"), this);
    rollbackButton_->setObjectName(QStringLiteral("monitorRollback"));
    rollbackButton_->setAccessibleName(tr("Restore the title's previous selection"));
    status_ = new QLabel(this);
    status_->setObjectName(QStringLiteral("monitorStatus"));
    status_->setAccessibleName(tr("Monitor status"));

    queue_ = new QTreeWidget(this);
    queue_->setObjectName(QStringLiteral("monitorQueue"));
    queue_->setAccessibleName(tr("Experiment runs"));
    queue_->setRootIsDecorated(false);
    queue_->setHeaderLabels({tr("Title"), tr("Run"), tr("State"), tr("Decision"), tr("Done"), tr("Pending"), tr("Failed"), tr("Updated")});
    queue_->installEventFilter(new KeyHook(queue_, {Qt::Key_Return, Qt::Key_Enter}, [this] { openSelected(); }));

    tabs_ = new QTabWidget(this);
    tabs_->setObjectName(QStringLiteral("monitorTabs"));
    summary_ = new QTextBrowser(tabs_);
    summary_->setObjectName(QStringLiteral("monitorSummary"));
    summary_->setOpenLinks(false);
    revisions_ = new QTreeWidget(tabs_);
    revisions_->setObjectName(QStringLiteral("monitorRevisions"));
    revisions_->setHeaderLabels({tr("Revision"), tr("State"), tr("Source SHA-256"), tr("Current")});
    diff_ = new QPlainTextEdit(tabs_);
    diff_->setObjectName(QStringLiteral("monitorDiff"));
    diff_->setReadOnly(true);
    scores_ = new QTableWidget(tabs_);
    scores_->setObjectName(QStringLiteral("monitorScores"));
    scores_->setColumnCount(7);
    scores_->setHorizontalHeaderLabels({tr("Choice"), tr("State"), tr("Chart delta"), tr("MIDI delta"), tr("From original"), tr("Eligible"), tr("Why")});
    scores_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    evidence_ = new QListWidget(tabs_);
    evidence_->setObjectName(QStringLiteral("monitorEvidence"));
    tabs_->addTab(summary_, tr("Title"));
    tabs_->addTab(revisions_, tr("Revisions"));
    tabs_->addTab(diff_, tr("Diff"));
    tabs_->addTab(scores_, tr("Scores"));
    tabs_->addTab(evidence_, tr("Evidence"));

    auto* top = new QHBoxLayout;
    top->addWidget(filter_, 1);
    top->addWidget(stateFilter_);
    top->addWidget(refreshButton_);
    top->addWidget(cancelButton_);
    top->addWidget(rollbackButton_);
    auto* split = new QSplitter(Qt::Vertical, this);
    split->addWidget(queue_);
    split->addWidget(tabs_);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addWidget(split, 1);
    layout->addWidget(status_);

    connect(filter_, &QLineEdit::textChanged, this, &ExperimentMonitorPanel::applyFilter);
    connect(stateFilter_, &QComboBox::currentIndexChanged, this, &ExperimentMonitorPanel::applyFilter);
    connect(refreshButton_, &QPushButton::clicked, this, &ExperimentMonitorPanel::refresh);
    connect(cancelButton_, &QPushButton::clicked, this, &ExperimentMonitorPanel::cancelSelected);
    connect(rollbackButton_, &QPushButton::clicked, this, &ExperimentMonitorPanel::rollbackSelectedTitle);
    connect(queue_, &QTreeWidget::itemDoubleClicked, this, [this] { openSelected(); });
    connect(queue_, &QTreeWidget::currentItemChanged, this, [this] { updateControls(); });
    connect(revisions_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item) {
        if (item && item->parent()) showDiff(item->parent()->data(0, Qt::UserRole).toString(), item->data(0, Qt::UserRole).toString());
    });
    auto* find = new QShortcut(QKeySequence::Find, this);
    connect(find, &QShortcut::activated, this, [this] { filter_->setFocus(Qt::ShortcutFocusReason); filter_->selectAll(); });
    filter_->installEventFilter(new KeyHook(filter_, {Qt::Key_Escape}, [this] { filter_->clear(); queue_->setFocus(Qt::ShortcutFocusReason); }));
    auto* reload = new QShortcut(QKeySequence::Refresh, this);
    connect(reload, &QShortcut::activated, this, &ExperimentMonitorPanel::refresh);
    timer_ = new QTimer(this);
    connect(timer_, &QTimer::timeout, this, &ExperimentMonitorPanel::refresh);
    setStatus(tr("Not loaded"));
    updateControls();
}

ExperimentMonitorPanel::~ExperimentMonitorPanel() = default;

void ExperimentMonitorPanel::setAutoRefresh(int milliseconds) {
    if (milliseconds > 0) timer_->start(milliseconds);
    else timer_->stop();
}

QString ExperimentMonitorPanel::statusText() const { return statusMessage_; }

void ExperimentMonitorPanel::setStatus(const QString& text) {
    statusMessage_ = text;
    status_->setText(text);
}

QString ExperimentMonitorPanel::selectedRunId() const {
    const auto* item = queue_->currentItem();
    return item ? item->data(0, Qt::UserRole).toString() : QString();
}

void ExperimentMonitorPanel::refresh() {
    const quint64 generation = ++listGeneration_;
    auto source = source_;
    auto* watcher = new QFutureWatcher<ListResult>(this);
    listWatcher_ = watcher;
    setStatus(tr("Loading runs..."));
    connect(watcher, &QFutureWatcher<ListResult>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        if (generation != listGeneration_) return;  // a newer refresh owns the view; drop this older answer
        listWatcher_ = nullptr;
        const ListResult r = watcher->result();
        if (r && r->ok()) {
            rows_ = r->value();
            connected_ = true;
            rowsStale_ = false;
            setStatus(tr("Connected. %1 runs, updated %2").arg(static_cast<int>(rows_.size())).arg(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"))));
        } else {
            connected_ = false;
            rowsStale_ = !rows_.empty();
            setStatus(tr("Disconnected: %1. Showing the last rows read, marked stale; refresh to reconnect.")
                          .arg(r ? q(r->error().message) : tr("no answer")));
        }
        rebuildQueue();
        emit runsLoaded();
    });
    watcher->setFuture(QtConcurrent::run([source] { return std::make_shared<Result<std::vector<monitor::RunRow>>>(source->listRuns()); }));
}

void ExperimentMonitorPanel::rebuildQueue() {
    const QString keep = selectedRunId();
    queue_->clear();
    for (const auto& r : rows_) {
        auto* item = new QTreeWidgetItem(queue_);
        QString state = q(r.state);
        if (r.stale) state += tr(" (no update)");
        if (rowsStale_) state += tr(" (stale)");
        item->setText(0, q(r.title));
        item->setText(1, q(r.runId.substr(0, 8)));
        item->setText(2, state);
        item->setText(3, q(r.decision));
        item->setText(4, QString::number(r.completed));
        item->setText(5, QString::number(r.pending));
        item->setText(6, QString::number(r.failed));
        item->setText(7, QDateTime::fromSecsSinceEpoch(r.updatedSeconds).toString(QStringLiteral("yyyy-MM-dd HH:mm:ss")));
        item->setData(0, Qt::UserRole, q(r.runId));
        item->setData(2, Qt::UserRole, q(r.state));
        item->setData(1, Qt::AccessibleTextRole, tr("run %1").arg(q(r.runId)));
        if (r.runId == keep.toStdString()) queue_->setCurrentItem(item);
    }
    applyFilter();
    if (!queue_->currentItem()) {
        for (int i = 0; i < queue_->topLevelItemCount(); ++i)
            if (!queue_->topLevelItem(i)->isHidden()) {
                queue_->setCurrentItem(queue_->topLevelItem(i));
                break;
            }
    }
    updateControls();
}

void ExperimentMonitorPanel::applyFilter() {
    const QString text = filter_->text().trimmed();
    const QString state = stateFilter_->currentData().toString();
    for (int i = 0; i < queue_->topLevelItemCount(); ++i) {
        auto* item = queue_->topLevelItem(i);
        const auto& r = rows_[static_cast<std::size_t>(i)];
        const bool textOk = text.isEmpty() || q(r.title).contains(text, Qt::CaseInsensitive) ||
                            q(r.runId).contains(text, Qt::CaseInsensitive) || q(r.question).contains(text, Qt::CaseInsensitive);
        const bool stateOk = state == QLatin1String("all") || q(r.state) == state;
        item->setHidden(!(textOk && stateOk));
    }
    if (queue_->currentItem() && queue_->currentItem()->isHidden()) queue_->setCurrentItem(nullptr);
    updateControls();
}

void ExperimentMonitorPanel::openSelected() {
    const QString runId = selectedRunId();
    if (runId.isEmpty()) return;
    const quint64 generation = ++detailGeneration_;
    auto source = source_;
    const std::string id = runId.toStdString();
    auto* watcher = new QFutureWatcher<DetailResult>(this);
    detailWatcher_ = watcher;
    setStatus(tr("Loading run %1...").arg(runId.left(8)));
    connect(watcher, &QFutureWatcher<DetailResult>::finished, this, [this, watcher, generation] {
        watcher->deleteLater();
        if (generation != detailGeneration_) return;
        detailWatcher_ = nullptr;
        const DetailResult r = watcher->result();
        if (r && r->ok()) {
            detail_ = r->value();
            setStatus(tr("Run %1: %2").arg(q(detail_->row.runId.substr(0, 8)), q(detail_->row.state)));
        } else {
            detail_.reset();
            connected_ = connected_ && r && r->error().code != "monitor.root.unavailable";
            setStatus(tr("Run details unavailable: %1").arg(r ? q(r->error().message) : tr("no answer")));
        }
        fillDetail();
        updateControls();
        tabs_->setFocus(Qt::OtherFocusReason);
        emit detailLoaded();
    });
    watcher->setFuture(QtConcurrent::run([source, id] { return std::make_shared<Result<monitor::RunDetail>>(source->detail(id)); }));
}

void ExperimentMonitorPanel::fillDetail() {
    summary_->clear();
    revisions_->clear();
    diff_->clear();
    scores_->setRowCount(0);
    evidence_->clear();
    if (!detail_) return;
    const auto& d = *detail_;
    QString html = tr("<h3>Title %1</h3><p>%2</p><p>State <b>%3</b>; stop <i>%4</i>; decision %5; promoted %6.</p>")
                       .arg(q(d.row.title).toHtmlEscaped(), q(d.row.question).toHtmlEscaped(), q(d.row.state), q(d.row.stop).toHtmlEscaped(),
                            q(d.row.decision).toHtmlEscaped(), d.row.promoted ? tr("yes") : tr("no"));
    if (d.pointer)
        html += tr("<p>Private selection: %1 (generation %2, %3 earlier).</p>")
                    .arg(q(d.pointer->revision).toHtmlEscaped()).arg(d.pointer->generation).arg(static_cast<int>(d.pointer->prior.size()));
    if (!d.protectedLanes.empty()) {
        QStringList lanes;
        for (const auto& l : d.protectedLanes) lanes << q(l);
        html += tr("<p>Protected lanes: %1</p>").arg(lanes.join(QStringLiteral(", ")).toHtmlEscaped());
    }
    if (d.row.stale) html += tr("<p><b>No update for a long time while running: the run may have stopped.</b></p>");
    summary_->setHtml(html);

    // Revision tree: parents first, children nested; candidates under the run's parent.
    std::map<std::string, QTreeWidgetItem*> items;
    for (const auto& n : d.revisions) {
        auto* item = new QTreeWidgetItem;
        item->setText(0, q(n.candidate ? tr("candidate %1").arg(q(n.label)).toStdString() : n.label));
        item->setText(1, q(n.state));
        item->setText(2, q(n.sourceSha.substr(0, std::min<std::size_t>(16, n.sourceSha.size()))));
        item->setText(3, n.current ? tr("current") : QString());
        item->setData(0, Qt::UserRole, q(n.id));
        items[n.id] = item;
    }
    std::vector<QTreeWidgetItem*> orphanParents;
    for (const auto& n : d.revisions) {
        auto* item = items[n.id];
        auto parent = items.find(n.parent);
        if (!n.parent.empty() && parent != items.end()) {
            parent->second->addChild(item);
        } else if (!n.parent.empty() && n.candidate) {
            // The candidates' parent has no stored record here (the reference): show it as a root once.
            auto* root = new QTreeWidgetItem;
            root->setText(0, q(n.parent));
            root->setText(1, tr("parent"));
            root->setData(0, Qt::UserRole, q(n.parent));
            items[n.parent] = root;
            revisions_->addTopLevelItem(root);
            root->addChild(item);
        } else {
            revisions_->addTopLevelItem(item);
        }
    }
    revisions_->expandAll();

    scores_->setRowCount(static_cast<int>(d.choices.size()));
    int row = 0;
    for (const auto& c : d.choices) {
        QString why = q(c.reason);
        if (!c.alias.empty()) why = tr("same request as %1").arg(q(c.alias));
        if (c.control) why = tr("control. ") + why;
        QStringList terms;
        for (const auto& [name, v] : c.terms) terms << QStringLiteral("%1=%2").arg(q(name)).arg(v, 0, 'f', 4);
        if (!terms.isEmpty()) why += (why.isEmpty() ? QString() : QStringLiteral("; ")) + tr("terms ") + terms.join(QStringLiteral(", "));
        const QString fromOriginal = c.chartFromOriginal || c.midiFromOriginal
                                         ? tr("chart %1, MIDI %2").arg(num(c.chartFromOriginal), num(c.midiFromOriginal))
                                         : tr("unknown");
        const QStringList cells = {q(c.id), q(c.state), num(c.chartDelta), num(c.midiDelta), fromOriginal,
                                   c.eligible ? (c.useful ? tr("yes, above the floor") : tr("yes")) : tr("no"), why};
        for (int col = 0; col < cells.size(); ++col) scores_->setItem(row, col, new QTableWidgetItem(cells[col]));
        ++row;
    }

    for (const auto& e : d.evidence) {
        QString text = q(e.label) + QStringLiteral("  ") + q(e.relativePath);
        if (!e.exists) text += tr("  (missing)");
        else if (!e.matches) text += tr("  (digest differs from the record)");
        auto* item = new QListWidgetItem(text, evidence_);
        item->setData(Qt::UserRole, q(e.relativePath));
        item->setToolTip(e.sha256.empty() ? tr("no recorded digest") : q(e.sha256));
    }
}

void ExperimentMonitorPanel::showDiff(const QString& fromRevision, const QString& toRevision) {
    if (!detail_) return;
    const quint64 generation = ++diffGeneration_;
    auto source = source_;
    const std::string run = detail_->row.runId, from = fromRevision.toStdString(), to = toRevision.toStdString();
    auto* watcher = new QFutureWatcher<DiffResult>(this);
    diffWatcher_ = watcher;
    connect(watcher, &QFutureWatcher<DiffResult>::finished, this, [this, watcher, generation, fromRevision, toRevision] {
        watcher->deleteLater();
        if (generation != diffGeneration_) return;
        diffWatcher_ = nullptr;
        const DiffResult r = watcher->result();
        QStringList lines;
        int protectedChanges = 0;
        if (r && r->ok()) {
            for (const auto& l : r->value()) {
                if (l.protectedLane) ++protectedChanges;
                lines << QStringLiteral("%1%2 %3").arg(QChar(l.op), l.protectedLane ? QStringLiteral("!") : QStringLiteral(" "), q(l.text));
            }
            lines.prepend(tr("%1 -> %2: %3 protected-lane change(s)").arg(fromRevision, toRevision).arg(protectedChanges));
        } else {
            lines << tr("Diff unavailable: %1").arg(r ? q(r->error().message) : tr("no answer"));
        }
        diff_->setPlainText(lines.join(QLatin1Char('\n')));
        tabs_->setCurrentWidget(diff_);
        emit diffLoaded();
    });
    watcher->setFuture(QtConcurrent::run([source, run, from, to] {
        return std::make_shared<Result<std::vector<monitor::DiffLine>>>(source->diff(run, from, to));
    }));
}

void ExperimentMonitorPanel::updateControls() {
    const auto* item = queue_->currentItem();
    const QString state = item ? item->data(2, Qt::UserRole).toString() : QString();
    cancelButton_->setEnabled(connected_ && item && (state == QLatin1String("queued") || state == QLatin1String("running")));
    rollbackButton_->setEnabled(connected_ && detail_ && detail_->pointer && !detail_->pointer->prior.empty() &&
                                item && detail_->row.runId == selectedRunId().toStdString());
}

void ExperimentMonitorPanel::cancelSelected() {
    const QString runId = selectedRunId();
    if (runId.isEmpty() || !cancelButton_->isEnabled()) return;
    if (!confirm_(tr("Cancel run"), tr("Ask run %1 to stop at its next step? Finished steps are kept; pending steps stay pending.").arg(runId.left(8)))) {
        emit actionFinished(false, tr("Cancel not confirmed; nothing was written."));
        return;
    }
    const auto st = source_->requestCancel(runId.toStdString());
    const QString message = st ? tr("Cancel requested for run %1.").arg(runId.left(8)) : tr("Cancel refused: %1").arg(q(st.error().message));
    setStatus(message);
    emit actionFinished(st.ok(), message);
    refresh();
}

void ExperimentMonitorPanel::rollbackSelectedTitle() {
    if (!detail_ || !detail_->pointer || !rollbackButton_->isEnabled()) return;
    const auto pointer = *detail_->pointer;
    if (!confirm_(tr("Roll back selection"),
                  tr("Restore title %1 to its previous selection %2? The current one, %3, stays on record.")
                      .arg(q(pointer.title), q(pointer.prior.back()), q(pointer.revision)))) {
        emit actionFinished(false, tr("Rollback not confirmed; nothing was written."));
        return;
    }
    const auto r = source_->rollback(pointer.title, pointer.generation);
    const QString message = r && !r->note.empty() ? q(r->note)
                              : r ? tr("Title %1 now selects %2 (generation %3).").arg(q(pointer.title), q(r->revision)).arg(r->generation)
                              : tr("Rollback refused: %1").arg(q(r.error().message));
    setStatus(message);
    emit actionFinished(r.ok(), message);
    openSelected();
}

}  // namespace mg::gui
