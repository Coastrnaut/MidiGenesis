// MG-600 Review hub wiring. See review_hub_wiring.h.
#include "review_hub_wiring.h"

#include <QAction>
#include <QDockWidget>
#include <QLabel>
#include <QPointer>
#include <QSettings>
#include <QStackedWidget>
#include <QTabWidget>

#include "compare_dock.h"
#include "mainwindow.h"
#include "midigenesis/shell/presentation.h"
#include "midigenesis/shell/review_hub.h"
#include "review_hub.h"
#include "role_views_host.h"
#include "studio_shell.h"
#include "timeline_compare_panel.h"

namespace mg::gui {

namespace rv = mg::shell::review;

namespace {
QString qs(std::string_view s) { return QString::fromUtf8(s.data(), int(s.size())); }

QString movedText(const char* viewId) {
    const auto* v = rv::findView(viewId);
    const auto* s = v ? rv::findSection(v->section) : nullptr;
    return s ? QObject::tr("Moved to Review > %1").arg(qs(s->label)) : QObject::tr("Moved to Review");
}

// The panel itself or the panel inside the scroll area the studio docks wrap it in.
template <class T>
T* inside(QWidget* w) {
    if (auto* t = qobject_cast<T*>(w)) return t;
    return w ? w->findChild<T*>() : nullptr;
}

QLabel* placeholderFor(QWidget* parent, const QString& text) {
    auto* label = new QLabel(text, parent);
    label->setWordWrap(true);
    label->setAccessibleName(text);
    label->setAccessibleDescription(text);
    return label;
}
}  // namespace

ReviewHub* buildReviewHub(MainWindow* window, QWidget* parent, ReviewHubWiringOptions options) {
    QPointer<StudioShell> shell = window->studioShell();
    ReviewHub::SettingsFactory prefs = std::move(options.prefs);
    if (!prefs && shell) prefs = [shell]() -> std::unique_ptr<QSettings> { return shell ? shell->userSettings() : nullptr; };
    auto* hub = new ReviewHub(std::move(prefs), parent);

    // AI composer tabs (MG-399/MG-465): the page leaves the composer tab widget when it is moved.
    if (auto* composer = window->findChild<QTabWidget*>(QStringLiteral("composerTabs"))) {
        for (const char* id : {"approvals", "workbench", "proposal", "variants"}) {
            for (int i = 0; i < composer->count(); ++i) {
                QWidget* page = composer->widget(i);
                if (page->property("mgTab").toString() == QLatin1String(id)) {
                    (void)hub->adoptView(QString::fromLatin1(id), page);
                    break;
                }
            }
        }
    }
    // Dock contents; the dock keeps a placeholder that says where the view went (MG-399 pattern).
    const struct { const char* dock; const char* view; } docks[] = {
        {"dockCompare", "compare"}, {"dockVariations", "variations"}, {"dockQuality", "quality"},
        {"dockEvaluation", "evaluation"}, {"dockRoles", "roles"},
    };
    for (const auto& d : docks) {
        auto* dock = window->findChild<QDockWidget*>(QString::fromLatin1(d.dock));
        if (!dock || !dock->widget()) continue;
        QWidget* content = dock->widget();
        dock->setWidget(placeholderFor(dock, movedText(d.view)));
        (void)hub->adoptView(QString::fromLatin1(d.view), content);
    }
    // MG-445 timeline comparison: built but reachable from no menu before; its one instance lives in Review > History.
    (void)hub->adoptView(QStringLiteral("timeline"), new TimelineComparisonPanel(window->document(), hub));

    if (options.adoptPages) {  // (the shell builds the hub in its constructor, before window->studioShell() is set)
        // MG-596 join: the Review page (which absorbs the Round 3 Analyze and History workspaces) holds this hub; the two
        // Round 3 pages become its Summary and Versions views (no placeholder: no workspace stack shows them any more).
        const struct { const char* page; const char* view; } pages[] = {{"analyzePage", "summary"}, {"historyPage", "versions"}};
        for (const auto& p : pages)
            if (auto* page = window->findChild<QWidget*>(QString::fromLatin1(p.page))) (void)hub->adoptView(QString::fromLatin1(p.view), page);
    }

    if (auto* roles = inside<RoleViewsHost>(hub->view(QStringLiteral("roles")))) {
        QPointer<RoleViewsHost> r = roles;
        hub->setInnerTabSelector(QStringLiteral("roles"), [r](const QString& id) { return r && r->showView(id); });
    }
    if (auto* cmp = inside<CompareDock>(hub->view(QStringLiteral("compare")))) {
        QPointer<CompareDock> c = cmp;
        QObject::connect(hub, &ReviewHub::sectionChanged, cmp, [c](const QString& id) {
            if (c && id == QLatin1String("compare")) c->refreshCandidates();
        });
    }
    for (const auto& a : rv::actions())
        if (a.kind == rv::ActionKind::Command) hub->bindCommand(qs(a.target), window->findChild<QAction*>(qs(a.target)));
    hub->refreshActions();
    return hub;
}

}  // namespace mg::gui
