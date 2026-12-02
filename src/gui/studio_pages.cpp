// Round 4 Studio tab task pages (MG-596). See studio_pages.h.
#include "studio_pages.h"

#include <QDockWidget>
#include <QStackedWidget>
#include <QTabBar>
#include <QTabWidget>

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

void StudioPages::setReviewTabs(QTabWidget* tabs) {
    review_ = tabs;
    connect(tabs, &QTabWidget::currentChanged, this, [this](int i) {
        if (syncing_ || i < 0) return;
        const QString id = review_->widget(i)->property("mgReviewSection").toString();
        const shell::Workspace ws = shell::workspaceForReviewSection(id.toStdString());
        // A click on a section tab is one interaction: the section's workspace becomes current (view state only).
        if (shell_->workspace() != ws) (void)shell_->switchTo(ws, shell::CommandSource::Button);
        else emit reviewSectionChanged(id);
    });
}

int StudioPages::addReviewSection(const QString& id, const QString& label, QWidget* section) {
    if (!review_ || !section || id.isEmpty() || reviewSectionIds().contains(id)) return -1;
    section->setProperty("mgReviewSection", id);
    syncing_ = true;
    const int i = review_->addTab(section, label);
    syncing_ = false;
    return i;
}

bool StudioPages::showReviewSection(const QString& id) {
    if (!review_) return false;
    for (int i = 0; i < review_->count(); ++i) {
        if (review_->widget(i)->property("mgReviewSection").toString() != id) continue;
        if (shell_->topTab() != shell::TopTab::Studio) (void)shell_->showTopTab(shell::TopTab::Studio);
        const shell::Workspace ws = shell::workspaceForReviewSection(id.toStdString());
        // The workspace first (it selects the overview or History section), then the asked section.
        if (shell_->workspace() != ws) (void)shell_->switchTo(ws, shell::CommandSource::Script);
        syncing_ = true;
        review_->setCurrentIndex(i);
        syncing_ = false;
        emit reviewSectionChanged(id);
        return true;
    }
    return false;
}

QString StudioPages::reviewSection() const {
    QWidget* w = review_ ? review_->currentWidget() : nullptr;
    return w ? w->property("mgReviewSection").toString() : QString();
}

QStringList StudioPages::reviewSectionIds() const {
    QStringList out;
    if (review_)
        for (int i = 0; i < review_->count(); ++i) out << review_->widget(i)->property("mgReviewSection").toString();
    return out;
}

}  // namespace mg::gui
