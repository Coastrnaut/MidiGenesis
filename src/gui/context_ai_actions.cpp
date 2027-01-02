// MG-594 contextual AI actions in the editors. See context_ai_actions.h.
#include "context_ai_actions.h"
#include "approval_inbox_panel.h"
#include "composer_tabs.h"

#include "ai_connection.h"

#include <QAction>
#include <QContextMenuEvent>
#include <QDateTime>
#include <QDockWidget>
#include <QEvent>
#include <QMenu>
#include <QTabWidget>
#include <QToolBar>
#include <QWidget>

#include "accessible_alerts.h"
#include "document.h"
#include "editors.h"
#include "mainwindow.h"
#include "pianoroll_raster.h"
#include "review_hub.h"
#include "studio_shell.h"
#include "timeline_view.h"

namespace mg::gui {

using namespace mg::orch;

namespace {

constexpr ContextActionKind kActions[] = {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise};

// Literal object names (the UX inventory extracts them): one per action and target.
void nameMenuItem(QAction* item, ContextActionKind a, ContextTargetKind t) {
    using A = ContextActionKind;
    using T = ContextTargetKind;
    if (a == A::Regenerate && t == T::Selection) item->setObjectName(QStringLiteral("aiActionRegenerateSelection"));
    else if (a == A::Vary && t == T::Selection) item->setObjectName(QStringLiteral("aiActionVarySelection"));
    else if (a == A::Revise && t == T::Selection) item->setObjectName(QStringLiteral("aiActionReviseSelection"));
    else if (a == A::Regenerate && t == T::Section) item->setObjectName(QStringLiteral("aiActionRegenerateSection"));
    else if (a == A::Vary && t == T::Section) item->setObjectName(QStringLiteral("aiActionVarySection"));
    else if (a == A::Revise && t == T::Section) item->setObjectName(QStringLiteral("aiActionReviseSection"));
    else if (a == A::Regenerate) item->setObjectName(QStringLiteral("aiActionRegenerateTrack"));
    else if (a == A::Vary) item->setObjectName(QStringLiteral("aiActionVaryTrack"));
    else item->setObjectName(QStringLiteral("aiActionReviseTrack"));
}

// The shared selection as an editor context (layered roll and arrangement timelines): the Qt-free MG-1584 conversion.
EditorContext fromSelection(const tl::SharedSelection& s, ContextSurface surface) { return orch::editorContextFromSelection(s, surface); }

}  // namespace

ContextAiActions::ContextAiActions(WorkspaceGetter workspace, QWidget* dialogParent, QObject* parent)
    : QObject(parent), workspace_(std::move(workspace)), dialogParent_(dialogParent) {
    setObjectName(QStringLiteral("contextAiActions"));
    toolbar_ = new QToolBar(tr("AI actions"), dialogParent);
    toolbar_->setObjectName(QStringLiteral("toolbarAiActions"));
    toolbar_->setAccessibleName(tr("AI actions"));
    auto make = [this](ContextActionKind kind, const QString& text, const QKeySequence& keys, const QString& tip) {
        auto* a = new QAction(text, toolbar_);
        a->setShortcut(keys);
        a->setShortcutContext(Qt::WindowShortcut);
        a->setToolTip(tip + QStringLiteral(" (") + keys.toString(QKeySequence::NativeText) + QStringLiteral(")"));
        a->setStatusTip(tip);
        connect(a, &QAction::triggered, this, [this, kind] { (void)runFromToolbar(kind); });
        toolbar_->addAction(a);
        if (auto* b = toolbar_->widgetForAction(a)) {
            b->setAccessibleName(text.isEmpty() ? tip : QString(text).remove(QLatin1Char('&')));
            b->setAccessibleDescription(tip);
        }
        return a;
    };
    regenerate_ = make(ContextActionKind::Regenerate, tr("AI &Regenerate"), QKeySequence(QStringLiteral("Ctrl+Alt+G")),
                       tr("Regenerate the selection, section or track as a candidate for approval"));
    vary_ = make(ContextActionKind::Vary, tr("AI &Vary"), QKeySequence(QStringLiteral("Ctrl+Alt+Y")),
                 tr("Make alternatives of the selection, section or track as candidates for approval"));
    revise_ = make(ContextActionKind::Revise, tr("AI Re&vise"), QKeySequence(QStringLiteral("Ctrl+Alt+E")),
                   tr("Revise the selected notes (or the section or track) as a candidate for approval"));
    regenerate_->setObjectName(QStringLiteral("actionAiRegenerate"));
    vary_->setObjectName(QStringLiteral("actionAiVary"));
    revise_->setObjectName(QStringLiteral("actionAiRevise"));
}

void ContextAiActions::setBranchGetter(std::function<QString()> branch) { branch_ = std::move(branch); }
void ContextAiActions::setBeforeRead(std::function<void()> flush) { flush_ = std::move(flush); }

void ContextAiActions::attach(QWidget* editor, ContextSurface surface, ContextReader reader) {
    if (!editor || find(editor)) return;
    editors_.push_back(Attached{editor, surface, std::move(reader)});
    editor->installEventFilter(this);
    if (!lastEditor_) lastEditor_ = editor;
}

std::vector<QWidget*> ContextAiActions::editors() const {
    std::vector<QWidget*> out;
    for (const auto& e : editors_)
        if (e.widget) out.push_back(e.widget);
    return out;
}

const ContextAiActions::Attached* ContextAiActions::find(QWidget* w) const {
    for (const auto& e : editors_)
        if (e.widget == w) return &e;
    return nullptr;
}

QAction* ContextAiActions::toolbarAction(ContextActionKind kind) const {
    return kind == ContextActionKind::Regenerate ? regenerate_ : kind == ContextActionKind::Vary ? vary_ : revise_;
}

void ContextAiActions::setProviderSeam(ContextProviderSeam seam, QString profile, QString model, bool mock, QString unavailable) {
    provider_ = ContextProviderInfo{std::move(seam), std::move(profile), std::move(model), mock, std::move(unavailable), {}, {}, {}, {}};
    bindAgain_ = {};
}

void ContextAiActions::post(const QString& text) {
    status_ = text;
    emit statusPosted(text);
}

bool ContextAiActions::eventFilter(QObject* watched, QEvent* event) {
    auto* w = qobject_cast<QWidget*>(watched);
    if (w && find(w)) {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::MouseButtonPress) lastEditor_ = w;
        if (event->type() == QEvent::ContextMenu) {
            lastEditor_ = w;
            auto* ce = static_cast<QContextMenuEvent*>(event);
            if (QMenu* m = buildMenu(w)) {
                const QPoint at = ce->reason() == QContextMenuEvent::Keyboard ? w->mapToGlobal(QPoint(w->width() / 4, w->height() / 4)) : ce->globalPos();
                m->popup(at);
                if (!m->actions().isEmpty()) m->setActiveAction(m->actions().first());
            }
            return true;
        }
    }
    return QObject::eventFilter(watched, event);
}

QMenu* ContextAiActions::buildMenu(QWidget* editor) {
    const Attached* a = find(editor);
    if (!a) return nullptr;
    auto* menu = new QMenu(tr("AI actions"), dialogParent_ ? dialogParent_.data() : editor);
    menu->setToolTipsVisible(true);  // MG-2582 AC-3: a menu hides its tooltips unless asked; an unavailable entry says why there too
    menu->setObjectName(QStringLiteral("contextAiMenu"));
    menu->setAccessibleName(tr("AI actions"));
    menu->setAttribute(Qt::WA_DeleteOnClose);
    lastMenu_ = menu;
    ws::WorkspaceService* svc = workspace_ ? workspace_() : nullptr;
    if (!svc) {
        auto* x = menu->addAction(tr("AI actions need a song workspace (open or create a song project)"));
        x->setObjectName(QStringLiteral("aiActionUnavailable"));
        x->setEnabled(false);
        return menu;
    }
    if (flush_) flush_();
    const QString branch = branch_ ? branch_() : QStringLiteral("main");
    auto snap = svc->snapshot(branch.toStdString());
    if (!snap.ok()) {
        auto* x = menu->addAction(tr("AI actions are not available: %1").arg(QString::fromStdString(snap.error().message)));
        x->setObjectName(QStringLiteral("aiActionUnavailable"));
        x->setEnabled(false);
        return menu;
    }
    const EditorContext ctx = a->reader ? a->reader() : EditorContext{};
    const auto avail = contextTargets(snap.value().envelope.score, ctx);
    const bool readOnly = svc->readOnly();
    QPointer<QWidget> target = editor;
    const bool barsFirst = ctx.newest == tl::SelectionPart::Range;
    for (const TargetAvailability& offer : avail) {  // MG-4079: what the person chose last comes first
        if (!menu->isEmpty()) menu->addSeparator();
        for (ContextActionKind act : kActions) {
            const ContextTargetKind tk = offer.kind;
            QString label = QString::fromStdString(contextActionLabel(act, tk));
            // The notes chosen before the bars are not shown as selected any more, so the entry says where they are.
            if (barsFirst && tk == ContextTargetKind::Selection && offer.available)
                label = tr("%1 in %2").arg(label, QString::fromStdString(offer.bars));
            QString reason;
            if (readOnly) reason = tr("the project is open read-only");
            else if (!offer.available) reason = QString::fromStdString(offer.reason);
            auto* item = menu->addAction(reason.isEmpty() ? label + QStringLiteral("...") : tr("%1 (%2)").arg(label, reason));
            nameMenuItem(item, act, tk);
            item->setEnabled(reason.isEmpty());
            item->setStatusTip(reason.isEmpty() ? tr("Preview first; the result is a candidate for your approval") : reason);
            item->setToolTip(item->statusTip());
            connect(item, &QAction::triggered, this, [this, target, act, tk] {
                if (target) (void)openAction(target, act, tk);
            });
        }
    }
    return menu;
}

ContextActionDialog* ContextAiActions::openAction(QWidget* editor, ContextActionKind action, ContextTargetKind target) {
    const Attached* a = find(editor);
    ws::WorkspaceService* svc = workspace_ ? workspace_() : nullptr;
    if (!a || !svc) {
        post(tr("AI actions need a song workspace (open or create a song project)."));
        return nullptr;
    }
    if (flush_) flush_();
    lastEditor_ = editor;
    // MG-1581 AC-3: one request builder for the menu and the toolbar.
    EditorContext context = a->reader ? a->reader() : EditorContext{};
    context.surface = a->surface;
    ContextActionRequest r = contextActionRequest(context, action, target, static_cast<std::uint64_t>(QDateTime::currentMSecsSinceEpoch() % 1000000));
    const QString branch = branch_ ? branch_() : QStringLiteral("main");
    auto* dlg = new ContextActionDialog(*svc, branch, r, provider(), dialogParent_ ? dialogParent_.data() : editor);
    dlg->setAttribute(Qt::WA_DeleteOnClose);
    dlg->setBeforeRead(flush_);
    dlg->setProviderReader([self = QPointer<ContextAiActions>(this)](bool rebind) {  // MG-4844; ruling 621
        return self ? (rebind ? self->provider() : self->boundProvider()) : ContextProviderInfo{};
    });
    connect(dlg, &ContextActionDialog::created, this, [this, dlg](const QString& id) {
        emit actionCreated(id);
        if (dlg->candidatesStored()) post(tr("AI action stored; its candidates wait in Approvals."));  // MG-4866: else the window says why not
    });
    connect(dlg, &ContextActionDialog::approvalsRequested, this, &ContextAiActions::approvalsRequested);
    lastDialog_ = dlg;
    dlg->show();
    return dlg;
}

ContextActionDialog* ContextAiActions::runFromToolbar(ContextActionKind action) {
    QWidget* editor = lastEditor_;
    if (!editor) {
        for (const auto& e : editors_)
            if (e.widget) {
                editor = e.widget;
                break;
            }
    }
    ws::WorkspaceService* svc = workspace_ ? workspace_() : nullptr;
    const Attached* a = editor ? find(editor) : nullptr;
    if (!a || !svc) {
        post(tr("AI actions need a song workspace and an editor."));
        return nullptr;
    }
    if (flush_) flush_();
    const QString branch = branch_ ? branch_() : QStringLiteral("main");
    auto snap = svc->snapshot(branch.toStdString());
    if (!snap.ok()) {
        post(QString::fromStdString(snap.error().message));
        return nullptr;
    }
    const auto avail = contextTargets(snap.value().envelope.score, a->reader ? a->reader() : EditorContext{});
    if (const auto t = toolbarTarget(avail)) return openAction(editor, action, *t);
    post(tr("No target for AI actions: %1").arg(QString::fromStdString(avail[0].reason)));
    return nullptr;
}

ContextAiActions* installContextAiActions(MainWindow* w) {
    auto* acts = new ContextAiActions([w]() -> ws::WorkspaceService* { return w->document() ? w->document()->workspaceService() : nullptr; }, w, w);
    acts->setBranchGetter([w]() -> QString {
        auto* doc = w->document();
        ws::DocumentBridge* b = doc ? doc->bridge() : nullptr;
        return b ? QString::fromStdString(b->head().branch.id.str()) : QStringLiteral("main");
    });
    // Pending edits are stored first so the preview sees the notes the person sees.
    acts->setBeforeRead([w] {
        if (w->document() && w->document()->attached()) (void)w->document()->revisionToken();
    });
    if (PianoRollWidget* roll = w->pianoRoll()) {
        QPointer<PianoRollWidget> r = roll;
        acts->attach(roll, ContextSurface::ClassicRoll, [r] {
            EditorContext c;
            c.surface = ContextSurface::ClassicRoll;
            if (!r) return c;
            if (r->selected()) c.notes = {r->selected()};
            if (r->track()) {
                c.activeTrack = r->track();
                c.tracks = {r->track()};
            }
            return c;
        });
    }
    if (StudioShell* shell = w->studioShell()) {
        tl::SharedSelection* sel = &shell->selection();
        if (LayeredRollWidget* roll = shell->layeredRoll())
            acts->attach(roll, ContextSurface::LayeredRoll, [sel] { return fromSelection(*sel, ContextSurface::LayeredRoll); });
        for (ArrangementTimelineView* tlv : {shell->editTimeline(), shell->arrangeTimeline()}) {
            if (!tlv) continue;
            QPointer<ArrangementTimelineView> view = tlv;
            acts->attach(tlv, ContextSurface::Timeline, [sel, view] {
                EditorContext c = fromSelection(*sel, ContextSurface::Timeline);
                if (view && c.fromBar == 0 && view->focusedMarker() && *view->focusedMarker() < view->markers().size()) {
                    const auto& m = view->markers()[*view->focusedMarker()];
                    c.fromBar = m.firstBar + 1;
                    c.toBar = m.firstBar + std::max(1, m.bars);
                }
                return c;
            });
        }
    }
    w->addToolBar(Qt::TopToolBarArea, acts->toolbar());
    // The shortcuts work from the whole window whether the toolbar is shown or not. The classic studio keeps its layout
    // (the toolbar starts hidden there and can be shown from the window's toolbar menu); the Studio 2.0 shell shows it.
    for (auto k : {ContextActionKind::Regenerate, ContextActionKind::Vary, ContextActionKind::Revise}) w->addAction(acts->toolbarAction(k));
    if (!w->studioShell()) acts->toolbar()->hide();
    // MG-4400: an Approvals tab that was opened before shows the new answers at once.
    const auto refreshApprovals = [w] {
        if (auto* inbox = w->findChild<ApprovalInboxPanel*>()) inbox->refreshKeepingSelection();
    };
    QObject::connect(acts, &ContextAiActions::actionCreated, w, refreshApprovals);
    QObject::connect(acts, &ContextAiActions::approvalsRequested, w, [w, refreshApprovals] {
        // The Studio 2.0 shell keeps the approvals in its Review page (as the AI activity links do).
        if (auto* sh = w->studioShell(); sh && sh->reviewHub() && sh->reviewHub()->view(QStringLiteral("approvals"))) {
            (void)sh->openCataloguePanel(QStringLiteral("tab:dockComposer/approvals"));
            if (auto* host = qobject_cast<WorkspacePanelHost*>(sh->reviewHub()->view(QStringLiteral("approvals")))) (void)host->ensurePanel();
            refreshApprovals();
            return;
        }
        refreshApprovals();
        auto* tabs = w->findChild<QTabWidget*>(QStringLiteral("composerTabs"));
        if (tabs)
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->widget(i)->property("mgTab").toString() == QStringLiteral("approvals")) tabs->setCurrentIndex(i);
        w->showPanel(QStringLiteral("dockComposer"));
    });
    QObject::connect(acts, &ContextAiActions::statusPosted, w, [w](const QString& text) {
        if (auto* alerts = w->alertCenter()) alerts->post(AlertKind::AiChange, AlertLevel::Polite, text);  // MG-4866: every time, also with the same words
    });
    // Round 4 integration: the provider route is the studio's connection chain (consent, budget, audit; MG-590 status).
    if (StudioAiConnection* c = findStudioAiConnection(w)) c->bindContextActions(acts);
    return acts;
}

}  // namespace mg::gui
