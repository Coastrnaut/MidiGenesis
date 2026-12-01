// MG-478 task queue controls panel.
#include "queue_controls_panel.h"

#include <utility>

#include <QCheckBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QShortcut>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "accessible_naming.h"

namespace mg::gui {

namespace {
QString q(const std::string& s) { return QString::fromStdString(s); }
QString stateText(orch::TaskState s) {
    switch (s) {
        case orch::TaskState::WaitingApproval: return QObject::tr("waiting for approval");
        case orch::TaskState::Uncertain: return QObject::tr("uncertain (a request may have been sent)");
        default: return q(std::string(orch::taskStateName(s)));
    }
}
}  // namespace

QueueControlsPanel::QueueControlsPanel(ws::WorkspaceStore& store, orch::SessionService& sessions, ws::SessionId session, QWidget* parent)
    : QWidget(parent), sessions_(&sessions), session_(std::move(session)), controls_(std::make_unique<orch::QueueControls>(store, sessions)) {
    setObjectName("queueControlsPanel");
    setAccessibleName(tr("Task queue controls"));
    auto* root = new QVBoxLayout(this);
    list_ = new QTreeWidget(this);
    list_->setObjectName("queueControlsList");
    list_->setAccessibleName(tr("Tasks of the session in queue order"));
    list_->setHeaderLabels({tr("Position"), tr("Task"), tr("Role"), tr("Region"), tr("State"), tr("Available")});
    list_->setRootIsDecorated(false);
    list_->setAllColumnsShowFocus(true);
    root->addWidget(list_, 2);
    auto* form = new QFormLayout();
    reason_ = new QLineEdit(this);
    reason_->setObjectName("queueControlsReason");
    reason_->setAccessibleName(tr("Reason for skipping or retrying (optional)"));
    form->addRow(tr("Rea&son"), reason_);
    acknowledge_ = new QCheckBox(tr("I understand that retrying an uncertain task may send and charge its request again"), this);
    acknowledge_->setObjectName("queueControlsAcknowledge");
    acknowledge_->setAccessibleName(acknowledge_->text());
    form->addRow(acknowledge_);
    root->addLayout(form);
    auto* buttons = new QHBoxLayout();
    earlier_ = new QPushButton(tr("Move earlier (Ctrl+Up)"), this);
    earlier_->setObjectName("queueControlsEarlier");
    earlier_->setAccessibleName(tr("Move the selected task earlier"));
    later_ = new QPushButton(tr("Move later (Ctrl+Down)"), this);
    later_->setObjectName("queueControlsLater");
    later_->setAccessibleName(tr("Move the selected task later"));
    retry_ = new QPushButton(tr("Retry (Alt+R)"), this);
    retry_->setObjectName("queueControlsRetry");
    retry_->setAccessibleName(tr("Retry the selected task"));
    skip_ = new QPushButton(tr("Skip (Alt+K)"), this);
    skip_->setObjectName("queueControlsSkip");
    skip_->setAccessibleName(tr("Skip the selected task"));
    refresh_ = new QPushButton(tr("Refresh (Alt+U)"), this);
    refresh_->setObjectName("queueControlsRefresh");
    refresh_->setAccessibleName(tr("Read the queue again"));
    for (auto* b : {earlier_, later_, retry_, skip_, refresh_}) buttons->addWidget(b);
    buttons->addStretch(1);
    root->addLayout(buttons);
    preview_ = new QPlainTextEdit(this);
    preview_->setObjectName("queueControlsPreview");
    preview_->setAccessibleName(tr("What the controls would do for the selected task, and why a control is unavailable"));
    preview_->setReadOnly(true);
    preview_->setTabChangesFocus(true);
    root->addWidget(preview_, 1);
    status_ = new QLabel(this);
    status_->setObjectName("queueControlsStatus");
    status_->setAccessibleDescription(tr("Queue controls status"));
    status_->setWordWrap(true);
    root->addWidget(status_);

    const std::pair<QPushButton*, QKeySequence> keys[] = {{earlier_, QKeySequence(Qt::CTRL | Qt::Key_Up)},
                                                          {later_, QKeySequence(Qt::CTRL | Qt::Key_Down)},
                                                          {retry_, QKeySequence(Qt::ALT | Qt::Key_R)},
                                                          {skip_, QKeySequence(Qt::ALT | Qt::Key_K)},
                                                          {refresh_, QKeySequence(Qt::ALT | Qt::Key_U)}};
    for (const auto& [b, k] : keys) {
        auto* sc = new QShortcut(k, this);
        sc->setContext(Qt::WidgetWithChildrenShortcut);
        connect(sc, &QShortcut::activated, b, [b] { if (b->isEnabled()) b->click(); });
        b->setAccessibleDescription(tr("Shortcut %1").arg(k.toString(QKeySequence::NativeText)));
    }
    connect(earlier_, &QPushButton::clicked, this, [this] { moveEarlier(); });
    connect(later_, &QPushButton::clicked, this, [this] { moveLater(); });
    connect(retry_, &QPushButton::clicked, this, [this] { retrySelected(); });
    connect(skip_, &QPushButton::clicked, this, [this] { skipSelected(); });
    connect(refresh_, &QPushButton::clicked, this, [this] { refresh(); });
    connect(list_, &QTreeWidget::currentItemChanged, this, [this] { updateControls(); });
    exposeLabelTextTree(this);
    refresh();
}

void QueueControlsPanel::refresh() {
    const QString keep = selectedKey();
    list_->clear();
    auto v = orch::readQueue(*sessions_, session_);
    if (!v.ok()) {
        view_ = {};
        status_->setText(tr("The queue could not be read: %1").arg(q(v.error().message)));
        updateControls();
        return;
    }
    view_ = std::move(v).take();
    for (const auto& e : view_.entries) {
        QStringList can;
        if (e.canEarlier) can << tr("earlier");
        if (e.canLater) can << tr("later");
        if (e.canRetry) can << (e.retryNeedsAcknowledgement ? tr("retry (acknowledgement needed)") : tr("retry"));
        if (e.canSkip) can << tr("skip");
        const QString region = e.region.song ? tr("whole song") : tr("%1 bars %2-%3").arg(q(e.region.label)).arg(e.region.fromBar).arg(e.region.toBar);
        auto* item = new QTreeWidgetItem(list_, {QString::number(e.queue + 1), q(e.key), q(e.role), region, stateText(e.state),
                                                 can.isEmpty() ? tr("none") : can.join(", ")});
        item->setData(0, Qt::UserRole, q(e.key));
        item->setData(0, Qt::AccessibleTextRole, q(e.text()));
    }
    if (!keep.isEmpty()) selectTask(keep);
    else if (list_->topLevelItemCount() > 0) list_->setCurrentItem(list_->topLevelItem(0));
    updateControls();
}

bool QueueControlsPanel::selectTask(const QString& key) {
    for (int i = 0; i < list_->topLevelItemCount(); ++i)
        if (list_->topLevelItem(i)->data(0, Qt::UserRole).toString() == key) {
            list_->setCurrentItem(list_->topLevelItem(i));
            updateControls();
            return true;
        }
    return false;
}

QString QueueControlsPanel::selectedKey() const {
    auto* it = list_ ? list_->currentItem() : nullptr;
    return it ? it->data(0, Qt::UserRole).toString() : QString();
}

const orch::QueueEntry* QueueControlsPanel::selected() const { return view_.entry(selectedKey().toStdString()); }

QStringList QueueControlsPanel::rowTexts() const {
    QStringList out;
    for (int i = 0; i < list_->topLevelItemCount(); ++i) out << list_->topLevelItem(i)->data(0, Qt::AccessibleTextRole).toString();
    return out;
}

QStringList QueueControlsPanel::keysInOrder() const {
    QStringList out;
    for (int i = 0; i < list_->topLevelItemCount(); ++i) out << list_->topLevelItem(i)->data(0, Qt::UserRole).toString();
    return out;
}

QString QueueControlsPanel::previewText() const { return preview_->toPlainText(); }
QString QueueControlsPanel::statusText() const { return status_->text(); }

void QueueControlsPanel::updateControls() {
    const auto* e = selected();
    earlier_->setEnabled(e && e->canEarlier);
    later_->setEnabled(e && e->canLater);
    retry_->setEnabled(e && e->canRetry);
    skip_->setEnabled(e && e->canSkip);
    if (!e) {
        preview_->setPlainText(tr("Select a task to see what the controls would do."));
        return;
    }
    auto line = [](const QString& what, bool can, const std::string& why) {
        return can ? QObject::tr("%1: available").arg(what) : QObject::tr("%1: not available - %2").arg(what, q(why));
    };
    QStringList t;
    t << q(e->text());
    t << line(tr("Move earlier"), e->canEarlier, e->earlierReason) << line(tr("Move later"), e->canLater, e->laterReason);
    t << (e->canRetry && e->retryNeedsAcknowledgement ? tr("Retry: available after you confirm that the request may be sent and charged again")
                                                      : line(tr("Retry"), e->canRetry, e->retryReason));
    t << (e->canSkip ? tr("Skip: available - the task is cancelled and nothing waits for it") : line(tr("Skip"), false, e->skipReason));
    preview_->setPlainText(t.join("\n"));
}

void QueueControlsPanel::report(bool ok, const QString& done, const QString& error) {
    const QString msg = ok ? done : tr("Not changed: %1").arg(error);
    refresh();
    status_->setText(msg);
}

bool QueueControlsPanel::moveEarlier() {
    const QString key = selectedKey();
    auto r = controls_->move(session_, key.toStdString(), orch::QueueMove::Earlier, view_.version, orch::TaskActor::user());
    report(r.ok(), tr("Moved %1 earlier.").arg(key), r.ok() ? QString() : q(r.error().message));
    return r.ok();
}

bool QueueControlsPanel::moveLater() {
    const QString key = selectedKey();
    auto r = controls_->move(session_, key.toStdString(), orch::QueueMove::Later, view_.version, orch::TaskActor::user());
    report(r.ok(), tr("Moved %1 later.").arg(key), r.ok() ? QString() : q(r.error().message));
    return r.ok();
}

bool QueueControlsPanel::retrySelected() {
    const QString key = selectedKey();
    auto r = controls_->retry(session_, key.toStdString(), view_.version, orch::TaskActor::user(), acknowledge_->isChecked(), reason_->text().toStdString());
    if (r.ok()) {
        acknowledge_->setChecked(false);
        reason_->clear();
    }
    report(r.ok(), tr("Retried %1: it is queued again. Nothing was sent.").arg(key), r.ok() ? QString() : q(r.error().message));
    return r.ok();
}

bool QueueControlsPanel::skipSelected() {
    const QString key = selectedKey();
    auto r = controls_->skip(session_, key.toStdString(), view_.version, orch::TaskActor::user(), reason_->text().toStdString());
    if (r.ok()) reason_->clear();
    report(r.ok(), tr("Skipped %1.").arg(key), r.ok() ? QString() : q(r.error().message));
    return r.ok();
}

}  // namespace mg::gui
