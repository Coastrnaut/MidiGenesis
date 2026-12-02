#pragma once
// Round 4 Studio tab task pages (MG-596): Create (Ctrl+1), Edit (Ctrl+2), Arrange (Ctrl+3), Review (Ctrl+4; Ctrl+5
// opens Review > History). Owned by StudioShell (StudioShell::studioPages()); a view layer only: placing a panel or
// switching a page never changes the song, its revision, the selection, locks or the transport.
//
// Seam for later Round 4 features (MG-598..MG-602):
// - addToPage(page, dock, area, levels): put an existing, named QDockWidget on a page's default layout (create the dock
//   with a literal object name in your own file so scripts/ux_gui_inventory.py sees it, and catalogue it in
//   docs/round4/ux/ia-catalogue.json). The dock stays one widget with one state; other pages hide it unless they list it.
// - addReviewSection(id, label, widget) / showReviewSection(id): sections of the Review page centre (MG-600 review hub).
//   "analyze" (overview) and "history" exist; every other section belongs to the Analyze workspace.
// - pageChanged / reviewSectionChanged signals.
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <map>
#include <vector>

#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/pages.h"

class QDockWidget;
class QTabBar;
class QTabWidget;
class QWidget;

namespace mg::gui {

class StudioShell;

class StudioPages : public QObject {
    Q_OBJECT
public:
    enum class Area { Left, Right, Bottom };
    enum class Levels { Both, ProfessionalOnly };

    explicit StudioPages(StudioShell* shell);

    // The centre widget of a page (objectName createPage, editPage, arrangePage, reviewPage).
    QWidget* pageWidget(mg::shell::StudioPage p) const;
    // The page tab bar under the header (objectName workspaceTabs, kept from MG-393): four tabs.
    QTabBar* pageTabs() const;
    mg::shell::StudioPage current() const;
    // One interaction: dispatches the page's workspace command (actionWorkspaceCompose, ...Edit, ...Arrange,
    // ...Analyze for Review); from the Panels tab it returns to the Studio tab first.
    bool showPage(mg::shell::StudioPage p, mg::shell::CommandSource source = mg::shell::CommandSource::Script);

    // Contextual panels. False when the dock is null or has no object name. Docks added here are managed by the page
    // layouts like the built-in ones (MG-395 table in midigenesis/shell/layout.h).
    bool addToPage(mg::shell::StudioPage page, QDockWidget* dock, Area area, Levels levels = Levels::Both);
    // Docks added through addToPage for a page and level (object names).
    QStringList addedPanels(mg::shell::StudioPage page, mg::shell::Level level) const;
    QStringList addedPanels() const;  // every added dock, once

    // Review sections (tabs of the Review page centre, objectName reviewSections). Returns the tab index or -1 when the
    // id is empty, taken, or the widget is null.
    int addReviewSection(const QString& id, const QString& label, QWidget* section);
    bool showReviewSection(const QString& id);
    QString reviewSection() const;  // id of the current section
    QStringList reviewSectionIds() const;
    QTabWidget* reviewSections() const { return review_; }

signals:
    void pageChanged(int page);
    void reviewSectionChanged(const QString& id);

private:
    friend class StudioShell;
    StudioShell* shell_;
    QPointer<QTabWidget> review_;
    struct Added {
        QPointer<QDockWidget> dock;
        mg::shell::StudioPage page;
        Area area;
        Levels levels;
    };
    std::vector<Added> added_;
    bool syncing_ = false;
    void setReviewTabs(QTabWidget* tabs);  // StudioShell::buildPages
};

}  // namespace mg::gui
