#pragma once
// Round 4 Studio tab task pages (MG-596): Create (Ctrl+1), Edit (Ctrl+2), Arrange (Ctrl+3), Review (Ctrl+4; Ctrl+5
// opens Review > History). Owned by StudioShell (StudioShell::studioPages()); a view layer only: placing a panel or
// switching a page never changes the song, its revision, the selection, locks or the transport.
//
// Seam for later Round 4 features:
// - addToPage(page, dock, area, levels): put an existing, named QDockWidget on a page's default layout (create the dock
//   with a literal object name in your own file so `mg_repo_check ux-gui-inventory` sees it, and catalogue it in
//   docs/lab/engineering/rounds/round4/ux/ia-catalogue.json). The dock stays one widget with one state; other pages hide it unless they list it.
// - The Review page's content is the MG-600 Review hub (reviewHub()); its sections are the Review sections:
//   showReviewSection(id), reviewSection(), reviewSectionIds(). "history" is the History workspace (Ctrl+5), every
//   other section the Analyze workspace (Ctrl+4 opens the hub's default section, Approvals, when History was in front).
// - pageChanged / reviewSectionChanged signals.
#include <QObject>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <vector>

#include "midigenesis/shell/commands.h"
#include "midigenesis/shell/pages.h"

class QDockWidget;
class QTabBar;
class QWidget;

namespace mg::gui {

class StudioShell;
class ReviewHub;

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

    // Review sections (the MG-600 hub's sections). showReviewSection switches to the Review page and the section's
    // workspace; false for an unknown id.
    ReviewHub* reviewHub() const;
    bool showReviewSection(const QString& id);
    QString reviewSection() const;  // id of the current section
    QStringList reviewSectionIds() const;

signals:
    void pageChanged(int page);
    void reviewSectionChanged(const QString& id);

private:
    friend class StudioShell;
    StudioShell* shell_;
    QPointer<ReviewHub> hub_;
    struct Added {
        QPointer<QDockWidget> dock;
        mg::shell::StudioPage page;
        Area area;
        Levels levels;
    };
    std::vector<Added> added_;
    bool syncing_ = false;
    void setReviewHub(ReviewHub* hub);  // StudioShell, once the docks the hub adopts exist
};

}  // namespace mg::gui
