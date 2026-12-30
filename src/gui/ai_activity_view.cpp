// MG-595 AI activity view. See ai_activity_view.h.
#include "ai_activity_view.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "panel_help.h"
#include "status_bar_fit.h"

#include <QDockWidget>
#include <functional>
#include <map>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QStatusBar>
#include <QTabWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "document.h"
#include "mainwindow.h"
#include "role_views_host.h"
#ifdef Q_OS_MACOS
#include "mac_enter_activates.h"  // MAC-RUN-011
#endif

namespace mg::gui {

using namespace mg::orch;

namespace {

constexpr int kKindRole = Qt::UserRole + 1;
constexpr int kIdRole = Qt::UserRole + 2;
constexpr int kSessionRole = Qt::UserRole + 3;

QTreeWidgetItem* section(QTreeWidget* tree, const QString& title, int count) {
    auto* item = new QTreeWidgetItem(tree, {QStringLiteral("%1 (%2)").arg(title).arg(count)});
    item->setFirstColumnSpanned(true);
    item->setExpanded(true);
    return item;
}

QTreeWidgetItem* row(QTreeWidgetItem* parent, const QString& text, const ActivityLink* link) {
    auto* item = new QTreeWidgetItem(parent, {text});
    item->setToolTip(0, text);
    if (link) {
        item->setData(0, kKindRole, int(link->kind));
        item->setData(0, kIdRole, QString::fromStdString(link->id));
        item->setData(0, kSessionRole, QString::fromStdString(link->session));
    }
    return item;
}

}  // namespace

AiActivityView::AiActivityView(WorkspaceGetter workspace, QWidget* parent) : QWidget(parent), workspace_(std::move(workspace)) {
    setObjectName(QStringLiteral("aiActivityView"));
    setAccessibleName(tr("AI activity"));
    auto* lay = new QVBoxLayout(this);
    auto* top = new QHBoxLayout;
    summaryLabel_ = new QLabel(this);
    summaryLabel_->setObjectName(QStringLiteral("aiActivitySummary"));
    summaryLabel_->setAccessibleName(tr("AI activity summary"));
    summaryLabel_->setWordWrap(true);
    top->addWidget(summaryLabel_, 1);
    refresh_ = new QPushButton(tr("&Refresh"), this);
    refresh_->setObjectName(QStringLiteral("aiActivityRefresh"));
    refresh_->setAccessibleDescription(tr("Reads the stored AI work again; nothing is sent"));
    top->addWidget(refresh_);
    lay->addLayout(top);
    tree_ = new QTreeWidget(this);
    tree_->setObjectName(QStringLiteral("aiActivityList"));
    tree_->setAccessibleName(tr("AI activity: tasks, sessions, approvals, actions and cost"));
    tree_->setAccessibleDescription(tr("Press Enter on a row to open its details"));
    tree_->setHeaderHidden(true);
    tree_->setColumnCount(1);
    tree_->setWordWrap(true);
    tree_->setUniformRowHeights(false);
    lay->addWidget(tree_, 1);
    auto* hint = new QLabel(tr("Counts come from the stored records; progress is counted, never estimated. Enter opens the details."), this);
    hint->setObjectName(QStringLiteral("aiActivityHint"));
    hint->setWordWrap(true);
    lay->addWidget(hint);
    connect(refresh_, &QPushButton::clicked, this, [this] { (void)refresh(); });
#ifdef Q_OS_MACOS
    enterActivates(tree_);  // MAC-RUN-011
#endif
    connect(tree_, &QTreeWidget::itemActivated, this, [this](QTreeWidgetItem* item, int) { (void)activateRow(item); });
    (void)refresh();
}

bool AiActivityView::refresh() {
    std::map<QString, bool> opened;  // MG-4131: a refused answer the person opened or closed stays so (the view refreshes itself)
    for (int i = 0; i < tree_->topLevelItemCount(); ++i)
        for (int k = 0; k < tree_->topLevelItem(i)->childCount(); ++k)
            if (auto* it = tree_->topLevelItem(i)->child(k); it->childCount() > 0) opened[it->data(0, kIdRole).toString()] = it->isExpanded();
    tree_->clear();
    activity_.reset();
    ws::WorkspaceService* svc = workspace_ ? workspace_() : nullptr;
    if (!svc) {
        summary_ = tr("AI: no song workspace");
        summaryLabel_->setText(tr("AI activity is recorded in a song workspace; open or create a song project to see it."));
        emit refreshed(summary_);
        return false;
    }
    SessionService sessions(svc->store());
    auto a = buildAiActivity(*svc, sessions);
    if (!a.ok()) {
        summary_ = tr("AI: activity not readable");
        summaryLabel_->setText(tr("The AI activity could not be read: %1").arg(QString::fromStdString(a.error().message)));
        emit refreshed(summary_);
        return false;
    }
    activity_ = std::move(a).take();
    const AiActivity& v = *activity_;
    summary_ = tr("AI: %1").arg(QString::fromStdString(v.summary()));
    summaryLabel_->setText(v.empty() ? tr("No AI work is recorded for this song.") : summary_);
    auto* now = section(tree_, tr("Working now"), int(v.now.size()));
    if (v.now.empty()) row(now, tr("Nothing is running."), nullptr);
    for (const auto& t : v.now) row(now, QString::fromStdString(t.text()), &t.link);
    auto* approvals = section(tree_, tr("Waiting for your approval"), int(v.approvals.size()));
    if (v.approvals.empty()) row(approvals, tr("Nothing waits for you."), nullptr);
    for (const auto& x : v.approvals) row(approvals, QString::fromStdString(x.text), &x.link);
    auto* sessionsItem = section(tree_, tr("Song sessions"), int(v.sessions.size()));
    if (v.sessions.empty()) row(sessionsItem, tr("No open song session."), nullptr);
    for (const auto& s : v.sessions) row(sessionsItem, QString::fromStdString(s.text()), &s.link);
    if (v.settledSessions)
        row(sessionsItem, tr("%n other open session(s) have every task finished.", nullptr, int(v.settledSessions)), nullptr);
    // MG-2583: a cancelled song stays visible, with what was sent after the cancel.
    auto* cancelledItem = section(tree_, tr("Recently cancelled"), int(v.cancelled.size()));
    if (v.cancelled.empty()) row(cancelledItem, tr("None."), nullptr);
    for (const auto& c : v.cancelled) row(cancelledItem, QString::fromStdString(c.text()), &c.link);
    if (v.earlierCancelled)
        row(cancelledItem, tr("%n earlier cancelled session(s).", nullptr, int(v.earlierCancelled)), nullptr);
    auto* actions = section(tree_, tr("Contextual actions needing attention"), int(v.actions.size()));
    if (v.actions.empty()) row(actions, tr("None."), nullptr);
    for (const auto& x : v.actions) row(actions, QString::fromStdString(x.label + " - " + x.stateText), &x.link);
    // MG-4131: answers that were received but refused; each opens to its notes.
    auto* refused = section(tree_, tr("Refused AI answers"), int(v.refused.size() + v.earlierRefused));
    if (v.refused.empty()) row(refused, tr("None."), nullptr);
    for (std::size_t i = 0; i < v.refused.size(); ++i) {
        const auto& x = v.refused[i];
        const QString id = QString::fromStdString(x.id);
        auto* item = row(refused, QString::fromStdString(x.text()), nullptr);
        item->setData(0, kIdRole, id);
        for (const auto& line : x.lines) row(item, QString::fromStdString(line), nullptr);
        if (x.notes && x.notes->size() > x.lines.size())
            row(item, tr("%n more note change(s) are kept.", nullptr, int(x.notes->size() - x.lines.size())), nullptr);
        const auto before = opened.find(id);
        item->setExpanded(before != opened.end() ? before->second : i == 0);
    }
    if (v.earlierRefused) row(refused, tr("%n earlier refused answer(s).", nullptr, int(v.earlierRefused)), nullptr);
    auto* cost = section(tree_, tr("Cost (recorded)"), v.cost ? 1 : 0);
    if (v.cost) row(cost, QString::fromStdString(v.cost->text()), &v.cost->link);
    else row(cost, tr("No provider attempt is recorded."), nullptr);
    for (const auto& n : v.notes) row(tree_->invisibleRootItem(), tr("Note: %1").arg(QString::fromStdString(n)), nullptr);
    emit refreshed(summary_);
    return true;
}

QString AiActivityView::summaryText() const { return summary_; }

QString AiActivityView::detailText() const {
    QString out;
    std::function<void(QTreeWidgetItem*, int)> walk = [&](QTreeWidgetItem* it, int depth) {
        for (int i = 0; i < it->childCount(); ++i) {
            out += QString(depth * 2, QLatin1Char(' ')) + it->child(i)->text(0) + QLatin1Char('\n');
            walk(it->child(i), depth + 1);
        }
    };
    walk(tree_->invisibleRootItem(), 0);
    return out;
}

bool AiActivityView::activateRow(QTreeWidgetItem* item) {
    if (!item || !item->data(0, kKindRole).isValid()) return false;
    ActivityLink link;
    link.kind = static_cast<ActivityLinkKind>(item->data(0, kKindRole).toInt());
    link.id = item->data(0, kIdRole).toString().toStdString();
    link.session = item->data(0, kSessionRole).toString().toStdString();
    emit detailsRequested(link);
    return true;
}

AiActivityButton::AiActivityButton(AiActivityView* view, QWidget* parent) : QToolButton(parent), view_(view) {
    setObjectName(QStringLiteral("aiActivityButton"));
    setAutoRaise(true);
    setToolButtonStyle(Qt::ToolButtonTextOnly);
    setAccessibleName(tr("AI activity"));
    setToolTip(tr("Show what the AI is doing now"));
    connect(view_, &AiActivityView::refreshed, this, [this](const QString&) { sync(); });
    sync();
}

void AiActivityButton::sync() {
    // MG-536 follow-up: "AI" alone while the status bar is crowded (large text); the summary stays in the tooltip.
    // MG-5359: approvals that wait count as a warning: the button then has no short text.
    const auto& activity = view_->activity();
    const bool waiting = activity && !activity->approvals.empty();
    setStatusBarCompactRank(this, 1);  // the AI work summary is the last text a crowded bar shortens
    setStatusBarTexts(this, view_->summaryText(), waiting ? view_->summaryText() : tr("AI"));
    setToolTip(view_->summaryText() + tr(". Opens the AI activity view."));
    setAccessibleDescription(view_->summaryText() + tr(". Opens the AI activity view."));
}

AiActivityView* installAiActivity(MainWindow* w) {
    auto* view = new AiActivityView([w]() -> ws::WorkspaceService* { return w->document() ? w->document()->workspaceService() : nullptr; }, w);
    // Studio 2.0 shell: a dock on the right (hidden until opened). Classic studio: a separate tool window, so the classic
    // dock set, its View > Panels commands and the MG-314 usability baseline stay unchanged. MG-584 decides the final home.
    QWidget* host = nullptr;
    if (w->studioShell()) {
        auto* dock = new QDockWidget(QObject::tr("AI activity"), w);
        dock->setObjectName(QStringLiteral("dockAiActivity"));
        // MG-599: like every dock, the view sits in a frameless PanelScrollArea that carries its catalogue help line.
        auto* scroll = new PanelScrollArea(dock);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setFocusPolicy(Qt::NoFocus);
        scroll->setWidget(view);
        dock->setWidget(scroll);
        w->addDockWidget(Qt::RightDockWidgetArea, dock);
        dock->hide();
        QObject::connect(dock, &QDockWidget::visibilityChanged, view, [view](bool visible) {
            if (visible) (void)view->refresh();  // opened from the status bar or a saved layout: read the records now
        });
        host = dock;
    } else {
        auto* window = new QWidget(w, Qt::Tool);
        window->setObjectName(QStringLiteral("aiActivityWindow"));
        window->setWindowTitle(QObject::tr("AI activity"));
        window->setAccessibleName(window->windowTitle());
        auto* lay = new QVBoxLayout(window);
        lay->setContentsMargins(0, 0, 0, 0);
        lay->addWidget(view);
        window->resize(520, 480);
        host = window;
    }
    auto* button = new AiActivityButton(view, w->statusBar());
    w->statusBar()->addPermanentWidget(button);
    QObject::connect(button, &QToolButton::clicked, w, [view, host] {
        (void)view->refresh();
        host->show();
        host->raise();
        if (host->isWindow()) host->activateWindow();
        view->tree()->setFocus(Qt::OtherFocusReason);
    });
    auto* timer = new QTimer(view);
    timer->setObjectName(QStringLiteral("aiActivityTimer"));
    timer->setInterval(5000);
    QObject::connect(timer, &QTimer::timeout, view, [view, w] {
        if (w->isVisible()) (void)view->refresh();
    });
    timer->start();
    auto composerTab = [w](const char* tab) {
        // MG-596 x MG-600: the approvals now live in the Review page's hub; open them there.
        if (auto* sh = w->studioShell(); sh && sh->reviewHub() && sh->reviewHub()->view(QString::fromLatin1(tab))) {
            (void)sh->openCataloguePanel(QStringLiteral("tab:dockComposer/") + QString::fromLatin1(tab));
            return;
        }
        if (auto* tabs = w->findChild<QTabWidget*>(QStringLiteral("composerTabs")))
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->widget(i)->property("mgTab").toString() == QLatin1String(tab)) tabs->setCurrentIndex(i);
        w->showPanel(QStringLiteral("dockComposer"));
    };
    QObject::connect(view, &AiActivityView::detailsRequested, w, [w, composerTab](const ActivityLink& link) {
        switch (link.kind) {
            case ActivityLinkKind::Task:
            case ActivityLinkKind::Session:
                if (auto* roles = w->findChild<RoleViewsHost*>()) {
                    roles->rebuild();
                    (void)roles->selectSession(QString::fromStdString(link.session));
                    (void)roles->showView(link.kind == ActivityLinkKind::Task ? QStringLiteral("cards") : QStringLiteral("progress"));
                    w->showPanel(QStringLiteral("dockRoles"));
                } else {
                    composerTab("run_controls");
                }
                break;
            case ActivityLinkKind::Approval:
            case ActivityLinkKind::Action: composerTab("approvals"); break;
            case ActivityLinkKind::Cost: composerTab("cost_tokens"); break;
        }
    });
    return view;
}

}  // namespace mg::gui
