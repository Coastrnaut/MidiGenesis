// Round 4 Studio tab task pages (MG-596). See studio_pages.h.
#include "studio_pages.h"

#include <QDockWidget>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>

#include "midigenesis/shell/review_hub.h"
#include "review_hub.h"

#include "mainwindow.h"
#include "studio_shell.h"

namespace mg::gui {

using shell::Level;
using shell::StudioPage;

StudioPages::StudioPages(StudioShell* shell) : QObject(shell), shell_(shell) {}

QWidget* StudioPages::pageWidget(StudioPage p) const { return shell_->page(shell::workspaceForPage(p)); }

QTabBar* StudioPages::pageTabs() const { return shell_->workspaceTabs(); }

StudioPage StudioPages::current() const { return shell_->currentPage(); }

bool StudioPages::showPage(StudioPage p, shell::CommandSource source) {
    if (shell_->topTab() != shell::TopTab::Studio) (void)shell_->showTopTab(shell::TopTab::Studio, source);
    if (current() == p && shell_->topTab() == shell::TopTab::Studio) return true;
    return shell_->switchTo(shell::workspaceForPage(p), source) && current() == p;
}

bool StudioPages::addToPage(StudioPage page, QDockWidget* dock, Area area, Levels levels) {
    if (!dock || dock->objectName().isEmpty()) return false;
    for (auto& a : added_)
        if (a.dock == dock && a.page == page) {  // re-registering updates the levels and area
            a.area = area;
            a.levels = levels;
            shell_->applyLayout(true);
            return true;
        }
    added_.push_back({dock, page, area, levels});
    shell_->applyLayout(true);
    return true;
}

QStringList StudioPages::addedPanels(StudioPage page, Level level) const {
    QStringList out;
    for (const auto& a : added_)
        if (a.dock && a.page == page && (a.levels == Levels::Both || level == Level::Professional) && !out.contains(a.dock->objectName()))
            out << a.dock->objectName();
    return out;
}

QStringList StudioPages::addedPanels() const {
    QStringList out;
    for (const auto& a : added_)
        if (a.dock && !out.contains(a.dock->objectName())) out << a.dock->objectName();
    return out;
}

void StudioPages::setReviewHub(ReviewHub* hub) {
    hub_ = hub;
    if (!hub) return;
    connect(hub, &ReviewHub::sectionChanged, this, [this](const QString& id) {
        if (syncing_) return;
        // A section chosen in the hub is one interaction: its workspace becomes current (view state only).
        const shell::Workspace ws = shell::workspaceForReviewSection(id.toStdString());
        if (shell_->currentPage() == shell::StudioPage::Review && shell_->workspace() != ws)
            (void)shell_->switchTo(ws, shell::CommandSource::Button);
        emit reviewSectionChanged(id);
    });
}

bool StudioPages::showReviewSection(const QString& id) {
    if (!hub_ || !reviewSectionIds().contains(id)) return false;
    if (shell_->topTab() != shell::TopTab::Studio) (void)shell_->showTopTab(shell::TopTab::Studio);
    const shell::Workspace ws = shell::workspaceForReviewSection(id.toStdString());
    // The workspace first (it selects History or the default section), then the asked section.
    if (shell_->workspace() != ws) (void)shell_->switchTo(ws, shell::CommandSource::Script);
    syncing_ = true;
    const bool ok = hub_->showSection(id);
    syncing_ = false;
    if (ok) emit reviewSectionChanged(id);
    return ok;
}

QString StudioPages::reviewSection() const { return hub_ ? hub_->currentSection() : QString(); }

QStringList StudioPages::reviewSectionIds() const {
    QStringList out;
    for (const auto& sec : shell::review::sections()) out << QString::fromUtf8(sec.id.data(), int(sec.id.size()));
    return out;
}

}  // namespace mg::gui

namespace mg::gui {
ReviewHub* StudioPages::reviewHub() const { return hub_.data(); }
}  // namespace mg::gui
