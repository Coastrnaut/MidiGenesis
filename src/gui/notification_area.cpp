// Studio 2.0 progress and notifications (MG-400). See notification_area.h.
#include "notification_area.h"

#include <QAccessible>
#include <QAction>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QStatusBar>
#include <QVBoxLayout>

#include "document.h"
#include "mainwindow.h"
#include "midigenesis/workspace/autosave.h"
#include "midigenesis/workspace/durability.h"
#include "panels.h"

namespace mg::gui {

QString noticeText(const mg::shell::Notice& n) {
    QStringList parts;
    parts << QString::fromStdString(n.title);
    if (n.count > 1) parts.last() += QStringLiteral(" (%1 times)").arg(n.count);
    if (!n.happened.empty()) parts << QObject::tr("What happened: %1").arg(QString::fromStdString(n.happened));
    if (!n.safe.empty()) parts << QObject::tr("What is safe: %1").arg(QString::fromStdString(n.safe));
    if (!n.notSaved.empty()) parts << QObject::tr("What is not saved: %1").arg(QString::fromStdString(n.notSaved));
    if (!n.details.empty()) parts << QObject::tr("Details: %1").arg(QString::fromStdString(n.details));
    if (n.resolved) parts << QObject::tr("Resolved.");
    return parts.join(QLatin1Char('\n'));
}

// ---------------- hub ----------------

NotificationHub::NotificationHub(MainWindow* window) : QObject(window), w_(window) {
    token_ = center_.subscribe([this] { emit changed(); });
    connect(w_->document(), &StudioDocument::saveStateChanged, this, &NotificationHub::onSaveState);
    connect(w_->jobs(), &JobManager::jobFinished, this, [this](int id, const QString& state) {
        center_.post(mg::shell::jobNotice(id, w_->jobs()->name(id).toStdString(), state.toStdString(),
                                          w_->jobs()->errorText(id).toStdString()));
    });
    connect(w_->jobs(), &JobManager::jobStarted, this, [this](int) { emit changed(); });
    connect(w_->jobs(), &JobManager::jobStateChanged, this, [this](int, const QString&) { emit changed(); });  // MG-547
    connect(w_->statusBar(), &QStatusBar::messageChanged, this, [this](const QString& text) {
        if (!text.trimmed().isEmpty()) center_.post(mg::shell::statusNotice(text.trimmed().toStdString()));
    });
    onSaveState();
}

NotificationHub::~NotificationHub() { center_.unsubscribe(token_); }

void NotificationHub::onSaveState() {
    const ws::SaveView v = w_->document()->saveView();
    const bool failed = w_->document()->attached() && v.state == ws::SaveState::Failed;
    if (failed) {
        std::optional<std::uint64_t> safe;
        const QString token = w_->document()->committedRevisionToken();
        if (auto t = ws::RevisionToken::parse(token.toStdString()); t.ok() && t.value().sequence > 0) safe = t.value().sequence;
        const std::string msg = v.error ? v.error->message : std::string();
        // Post once per failure episode (a refresh of the same failure keeps the notice, not a new one).
        const mg::shell::Notice* existing = center_.find("save");
        if (!saveFailed_ || !existing || existing->resolved) center_.post(mg::shell::saveFailedNotice(safe, msg));
        saveFailed_ = true;
    } else if (saveFailed_) {
        saveFailed_ = false;
        (void)center_.resolve("save");
    }
}

void NotificationHub::runAction(const QString& id, std::uint64_t notice) {
    if (id == QLatin1String("retrySave")) {
        if (QAction* a = w_->retrySaveAction()) a->trigger();
    } else if (id == QLatin1String("openJobs")) {
        w_->showPanel(QStringLiteral("dockJobs"));
    } else if (id == QLatin1String("useComposedSong")) {  // MG-3935
        std::optional<int> job;  // MG-4499: two can be kept, each with its notice
        for (const auto& n : center_.notices())
            if (n.id == notice && n.key.rfind("job:", 0) == 0) job = std::stoi(n.key.substr(4));
        (void)w_->useComposedSong(job);
    } else if (id == QLatin1String("showKeptPlans")) {  // MG-4802
        w_->showKeptPlans();
    } else if (id == QLatin1String("details")) {
        w_->showPanel(QStringLiteral("dockNotifications"));
        emit detailsRequested(notice);
    } else if (id == QLatin1String("exportArchive")) {  // MG-1315: File > Export Portable Archive... (its own dialog picks the target)
        if (QAction* a = w_->findChild<QAction*>(QStringLiteral("actionExportArchive"))) a->trigger();
    } else if (id == QLatin1String("dismiss")) {
        (void)center_.dismiss(notice);
    }
}

mg::shell::JobCounts NotificationHub::jobCounts() const {
    std::vector<std::string> states;
    for (const QString& s : w_->jobs()->states()) states.push_back(s.toStdString());
    return mg::shell::countJobs(states);
}

// ---------------- banner ----------------

NotificationBanner::NotificationBanner(NotificationHub* hub, QWidget* parent) : QWidget(parent), hub_(hub) {
    setObjectName(QStringLiteral("notificationBanner"));
    setAccessibleName(tr("Notification"));
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(6, 2, 6, 2);
    title_ = new QLabel(this);
    title_->setObjectName(QStringLiteral("notificationTitle"));
    title_->setTextFormat(Qt::PlainText);
    QFont f = title_->font();
    f.setBold(true);
    title_->setFont(f);
    body_ = new QLabel(this);
    body_->setObjectName(QStringLiteral("notificationBody"));
    body_->setTextFormat(Qt::PlainText);
    body_->setWordWrap(true);
    row->addWidget(title_);
    row->addWidget(body_, 1);
    actionRow_ = new QHBoxLayout();
    row->addLayout(actionRow_);
    dismiss_ = new QPushButton(tr("Dismiss"), this);
    dismiss_->setObjectName(QStringLiteral("notificationDismiss"));
    dismiss_->setAccessibleName(tr("Dismiss the notification"));
    details_ = new QPushButton(tr("Details"), this);
    details_->setObjectName(QStringLiteral("notificationDetailsButton"));
    details_->setAccessibleName(tr("Show the notification details"));
    row->addWidget(details_);
    row->addWidget(dismiss_);
    connect(details_, &QPushButton::clicked, this, [this] { hub_->runAction(QStringLiteral("details"), shown_); });
    connect(dismiss_, &QPushButton::clicked, this, [this] { hub_->runAction(QStringLiteral("dismiss"), shown_); });
    connect(hub_, &NotificationHub::changed, this, &NotificationBanner::refresh);
    refresh();
}

void NotificationBanner::refresh() {
    const auto b = hub_->center().banner();
    if (!b) {
        shown_ = 0;
        setVisible(false);
        return;
    }
    const bool fresh = b->id != shown_ || !isVisible();
    shown_ = b->id;
    title_->setText(QString::fromStdString(b->title));
    QStringList body;
    if (!b->happened.empty()) body << QString::fromStdString(b->happened);
    if (!b->safe.empty()) body << QString::fromStdString(b->safe);
    if (!b->notSaved.empty()) body << tr("Not saved: %1").arg(QString::fromStdString(b->notSaved));
    body_->setText(body.join(QLatin1Char(' ')));
    const QString text = noticeText(*b);
    setAccessibleDescription(text);
    title_->setAccessibleDescription(tr("Notification"));
    body_->setAccessibleDescription(text);
    for (QPushButton* p : actions_) p->deleteLater();
    actions_.clear();
    for (const auto& a : b->actions) {
        auto* p = new QPushButton(QString::fromStdString(a.label), this);
        p->setObjectName(QStringLiteral("notificationAction"));
        p->setAccessibleName(QString::fromStdString(a.label));
        const QString id = QString::fromStdString(a.id);
        const std::uint64_t nid = b->id;
        connect(p, &QPushButton::clicked, this, [this, id, nid] { hub_->runAction(id, nid); });
        actionRow_->addWidget(p);
        actions_ << p;
    }
    setVisible(true);
    if (fresh && b->severity == mg::shell::Severity::Error) {
        // Announce without moving focus (WCAG 2.2 SC 4.1.3 by analogy; S724).
        QAccessibleEvent ev(this, QAccessible::Alert);
        QAccessible::updateAccessibility(&ev);
    }
}

// ---------------- panel ----------------

NotificationsPanel::NotificationsPanel(NotificationHub* hub, MainWindow* window, QWidget* parent)
    : QWidget(parent), hub_(hub), w_(window) {
    setObjectName(QStringLiteral("notificationsPanel"));
    setAccessibleName(tr("Notifications"));
    auto* root = new QVBoxLayout(this);
    jobs_ = new QLabel(this);
    jobs_->setObjectName(QStringLiteral("jobSummary"));
    jobs_->setTextFormat(Qt::PlainText);
    auto* top = new QHBoxLayout();
    top->addWidget(jobs_, 1);
    auto* open = new QPushButton(tr("Open Jobs"), this);
    open->setObjectName(QStringLiteral("notificationsOpenJobs"));
    open->setAccessibleName(tr("Open the Jobs panel"));
    connect(open, &QPushButton::clicked, this, [this] { hub_->runAction(QStringLiteral("openJobs")); });
    top->addWidget(open);
    root->addLayout(top);
    list_ = new QListWidget(this);
    list_->setObjectName(QStringLiteral("notificationList"));
    list_->setAccessibleName(tr("Notification history"));
    root->addWidget(list_, 1);
    details_ = new QPlainTextEdit(this);
    details_->setObjectName(QStringLiteral("notificationDetails"));
    details_->setAccessibleName(tr("Notification details"));
    details_->setReadOnly(true);
    details_->setTabChangesFocus(true);
    root->addWidget(details_, 1);
    connect(list_, &QListWidget::currentRowChanged, this, [this](int) { showDetails(); });
    connect(hub_, &NotificationHub::changed, this, &NotificationsPanel::refresh);
    connect(hub_, &NotificationHub::detailsRequested, this, &NotificationsPanel::selectNotice);
    refresh();
}

void NotificationsPanel::selectNotice(std::uint64_t id) {
    for (int i = 0; i < list_->count(); ++i)
        if (list_->item(i)->data(Qt::UserRole).toULongLong() == id) {
            list_->setCurrentRow(i);
            details_->setFocus(Qt::OtherFocusReason);
            return;
        }
}

void NotificationsPanel::refresh() {
    const QString summary = QString::fromStdString(mg::shell::jobSummaryText(hub_->jobCounts()));
    jobs_->setText(tr("Background jobs: %1").arg(summary));
    jobs_->setAccessibleDescription(tr("Background jobs by actual state"));
    const std::uint64_t keep = list_->currentItem() ? list_->currentItem()->data(Qt::UserRole).toULongLong() : 0;
    list_->clear();
    int select = -1;
    for (const auto& n : hub_->center().notices()) {
        QString line = QStringLiteral("[%1] %2").arg(QString::fromUtf8(mg::shell::severityId(n.severity).data()),
                                                    QString::fromStdString(n.title));
        if (n.count > 1) line += QStringLiteral(" (%1)").arg(n.count);
        if (n.resolved) line += tr(" - resolved");
        auto* item = new QListWidgetItem(line, list_);
        item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(n.id));
        item->setData(Qt::AccessibleTextRole, line);
        if (n.id == keep) select = list_->count() - 1;
    }
    if (select >= 0) list_->setCurrentRow(select);
    showDetails();
}

void NotificationsPanel::showDetails() {
    const auto* item = list_->currentItem();
    if (!item) {
        details_->setPlainText(list_->count() ? tr("Select a notification to read its details.") : tr("No notifications."));
        return;
    }
    const std::uint64_t id = item->data(Qt::UserRole).toULongLong();
    for (const auto& n : hub_->center().notices())
        if (n.id == id) {
            details_->setPlainText(noticeText(n));
            return;
        }
}

}  // namespace mg::gui
