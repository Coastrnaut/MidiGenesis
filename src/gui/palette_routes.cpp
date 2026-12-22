// Default routes of the catalogue command palette (MG-598). See palette_routes.h.
#include "palette_routes.h"
#include "midigenesis/shell/pages.h"
#include "midigenesis/shell/review_hub.h"
#include "panels_tab.h"
#include "review_hub.h"
#include "studio_shell.h"

#include <QAction>
#include <QDockWidget>
#include <QPointer>
#include <QTabWidget>
#include <functional>

#include "mainwindow.h"
#include "shell_presentation.h"

namespace mg::gui {

namespace {
QString q(std::string_view s) { return QString::fromUtf8(s.data(), static_cast<qsizetype>(s.size())); }

QAction* liveAction(MainWindow& w, const QString& id) { return id.isEmpty() ? nullptr : w.findChild<QAction*>(id); }

QDockWidget* dockOf(QWidget* widget) {
    for (QWidget* p = widget; p; p = p->parentWidget())
        if (auto* d = qobject_cast<QDockWidget*>(p)) return d;
    return nullptr;
}

// The tab page `tab` of dock `dock` (page property mgTab or roleView); index in *index.
QTabWidget* findTab(MainWindow& w, const QString& dock, const QString& tab, int* index) {
    auto* d = w.findChild<QDockWidget*>(dock);
    if (!d) return nullptr;
    for (auto* tabs : d->findChildren<QTabWidget*>()) {
        for (int i = 0; i < tabs->count(); ++i) {
            QWidget* page = tabs->widget(i);
            if (page->property("mgTab").toString() == tab || page->property("roleView").toString() == tab) {
                *index = i;
                return tabs;
            }
        }
    }
    return nullptr;
}

// MG-2789: in the studio2 shell the MGL plan, Generators, Roles, AI providers and Finding audition docks are anchored
// only in the Panels tab (pages.h panelsTabOnlyDock); their entries open there. The dock name, or empty.
QString panelsTabDock(MainWindow& w, const mg::shell::IaItem& item) {
    StudioShell* sh = w.studioShell();
    if (!sh || !sh->panelsTab()) return {};
    const auto ref = mg::shell::panelRefForItem(item.id);
    if (!ref || !mg::shell::panelsTabOnlyDock(ref->dock)) return {};
    const QString dock = q(ref->dock);
    return w.findChild<QDockWidget*>(dock) ? dock : QString();
}

// The page `tab` (mgTab or roleView) wherever a Panels-tab-only dock's content is now: its dock, the Panels tab or
// the Review hub. Null when the view does not exist (the Roles session views need a song workspace).
QWidget* placedTabPage(MainWindow& w, const QString& dock, const QString& tab) {
    StudioShell* sh = w.studioShell();
    const QList<QWidget*> roots{w.findChild<QDockWidget*>(dock), sh ? sh->panelsTab()->host() : nullptr, sh ? sh->reviewHub() : nullptr};
    for (QWidget* root : roots) {
        if (!root) continue;
        for (auto* tabs : root->findChildren<QTabWidget*>())
            for (int i = 0; i < tabs->count(); ++i)
                if (tabs->widget(i)->property("mgTab").toString() == tab || tabs->widget(i)->property("roleView").toString() == tab)
                    return tabs->widget(i);
    }
    return nullptr;
}

QWidget* findPanelClass(MainWindow& w, const QString& className) {
    for (auto* x : w.findChildren<QWidget*>()) {
        const QString cls = QString::fromLatin1(x->metaObject()->className());
        if (cls == className || cls.endsWith(QStringLiteral("::") + className)) return x;
    }
    return nullptr;
}

// One resolution for both the reason and the opening. Returns an empty reason and fills `open` when it can open.
QString resolvePanel(MainWindow& w, const mg::shell::IaItem& item, std::function<bool()>* open) {
    const QString local = q(item.localId());
    // MG-2789: a tab of a Panels-tab-only dock (studio2) that does not exist now is listed as unavailable, with why
    if (const QString dock = panelsTabDock(w, item); !dock.isEmpty() && item.kind == "tab" && !placedTabPage(w, dock, local.section(QLatin1Char('/'), 1)))
        return dock == QLatin1String("dockRoles") ? QObject::tr("Not available now: open a song workspace with a role session to see this view.")
                                                  : QObject::tr("Not available now: this view is not shown in this session.");
    // 0. MG-596 x MG-600: an item the Review page's hub serves (approvals, compare, history, ...) opens there.
    if (StudioShell* sh = w.studioShell(); sh && sh->reviewHub() && mg::shell::review::routeFor(item.id)) {
        const QString id = q(item.id);
        if (open) *open = [sh, id] { return sh->openCataloguePanel(id); };
        return {};
    }
    // 0b. a panel the studio2 shell anchors only in the Panels tab opens there (its tab in front)
    if (!panelsTabDock(w, item).isEmpty()) {
        StudioShell* sh = w.studioShell();
        const QString id = q(item.id);
        if (open) *open = [sh, id] { return sh->openCataloguePanel(id); };
        return {};
    }
    // 1. a command the panel covers (View > Panels, View > Roles); handles consolidated docks and dynamic tabs
    for (const auto& c : item.covers) {
        if (std::string_view(c).rfind("action:", 0) != 0) continue;
        const QString id = q(std::string_view(c).substr(7));
        if (QAction* a = liveAction(w, id)) {
            if (!a->isEnabled()) return a->statusTip().isEmpty() ? QObject::tr("Not available now") : a->statusTip();
            if (open) *open = [&w, id] { return runWindowCommand(w, id); };
            return {};
        }
    }
    if (item.kind == "dock") {
        if (w.findChild<QDockWidget*>(local)) {
            if (open) *open = [&w, local] {
                w.showPanel(local);
                return true;
            };
            return {};
        }
    } else if (item.kind == "tab") {
        const QString dock = local.section(QLatin1Char('/'), 0, 0);
        const QString tab = local.section(QLatin1Char('/'), 1);
        int index = -1;
        if (findTab(w, dock, tab, &index)) {
            if (open) *open = [&w, dock, tab] {
                int i = -1;
                QTabWidget* tabs = findTab(w, dock, tab, &i);
                if (!tabs) return false;
                tabs->setCurrentIndex(i);
                w.showPanel(dock);
                tabs->setCurrentIndex(i);
                return true;
            };
            return {};
        }
    } else if (item.kind == "panel") {
        if (QWidget* x = findPanelClass(w, local)) {
            QPointer<QWidget> guard(x);
            if (open) *open = [&w, guard] {
                if (!guard) return false;
                if (QDockWidget* d = dockOf(guard)) w.showPanel(d->objectName());
                guard->show();
                return true;
            };
            return {};
        }
    }
    // a covered dock (classic shell: dockModels for the AI setup tab)
    for (const auto& c : item.covers) {
        if (std::string_view(c).rfind("dock:", 0) != 0) continue;
        const QString dock = q(std::string_view(c).substr(5));
        if (w.findChild<QDockWidget*>(dock)) {
            if (open) *open = [&w, dock] {
                w.showPanel(dock);
                return true;
            };
            return {};
        }
    }
    return QObject::tr("This panel is not placed in this window yet.");
}
}  // namespace

bool runWindowCommand(MainWindow& w, const QString& id) {
    QAction* a = liveAction(w, id);
    if (!a || !a->isEnabled()) return false;
    auto& disp = w.presentation()->dispatcher();
    if (disp.has(id.toStdString())) return w.presentation()->dispatch(id, mg::shell::CommandSource::Search);
    a->trigger();
    return true;
}

QString panelUnavailableReason(MainWindow& w, const mg::shell::IaItem& item) { return resolvePanel(w, item, nullptr); }

bool openPanelDefault(MainWindow& w, const mg::shell::IaItem& item) {
    std::function<bool()> open;
    if (!resolvePanel(w, item, &open).isEmpty() || !open) return false;
    return open();
}

QWidget* panelWidget(MainWindow& w, const mg::shell::IaItem& item) {
    const QString local = q(item.localId());
    if (StudioShell* sh = w.studioShell(); sh && sh->reviewHub()) {
        if (const auto route = mg::shell::review::routeFor(item.id)) {
            ReviewHub* hub = sh->reviewHub();
            for (const auto v : {route->view, route->section})
                if (!v.empty())
                    if (QWidget* x = hub->view(q(v)); x && x->isVisible()) return x;
            return hub;
        }
    }
    // a Panels-tab-only panel (studio2): its content there, or the tab page of a tab entry
    if (!panelsTabDock(w, item).isEmpty()) {
        QWidget* host = w.studioShell()->panelsTab()->host();
        if (item.kind == "tab") return placedTabPage(w, panelsTabDock(w, item), local.section(QLatin1Char('/'), 1));
        const auto held = host->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
        return held.isEmpty() ? host : held.front();
    }
    // a command the panel covers opened it: find the dock or widget it shows by the same names as below
    if (item.kind == "dock") {
        if (auto* d = w.findChild<QDockWidget*>(local)) return d->widget() ? d->widget() : d;
    } else if (item.kind == "tab") {
        int index = -1;
        if (QTabWidget* tabs = findTab(w, local.section(QLatin1Char('/'), 0, 0), local.section(QLatin1Char('/'), 1), &index))
            return tabs->widget(index);
    } else if (item.kind == "panel") {
        if (QWidget* x = findPanelClass(w, local)) return x;
    }
    for (const auto& c : item.covers) {
        if (std::string_view(c).rfind("dock:", 0) != 0) continue;
        if (auto* d = w.findChild<QDockWidget*>(q(std::string_view(c).substr(5)))) return d->widget() ? d->widget() : d;
    }
    return nullptr;
}

bool openSettingDefault(MainWindow& w, const mg::shell::PaletteEntry& entry) {
    const auto& cat = mg::shell::embeddedIaCatalogue();
    // a settings command runs as its menu item
    if (!entry.commandIds.empty() && entry.kind == mg::shell::PaletteKind::Setting && liveAction(w, q(entry.id))) return runWindowCommand(w, q(entry.id));
    const mg::shell::IaItem* item = cat.ok() ? cat.value().find(entry.catalogueId) : nullptr;
    const std::string shell = w.shellName().toStdString();
    if (item && item->isPanel()) return openPanelDefault(w, *item);
    if (item && item->kind == "dialog" && !item->keys.empty()) {
        for (const auto& other : cat.value().items) {
            if (other.kind != "action" || other.keys != item->keys || !other.inShell(shell)) continue;
            if (runWindowCommand(w, q(other.localId()))) return true;
        }
    }
    // the section's place
    const std::string& s = entry.section;
    if (cat.ok()) {
        if (s == "ai") {
            if (const auto* p = cat.value().find("tab:dockProviders/setup")) return openPanelDefault(w, *p);
        } else if (s == "audio_midi") {
            if (const auto* p = cat.value().find("dock:instrumentPreviewDock")) return openPanelDefault(w, *p);
        }
    }
    if (s == "keyboard") return runWindowCommand(w, QStringLiteral("actionKeyboardShortcuts"));
    if (s == "advanced") return runWindowCommand(w, QStringLiteral("actionStorageCleanup"));
    return false;
}

}  // namespace mg::gui
