#pragma once
// MG-600 Review hub wiring: builds the hub for a Studio 2.0 window. It moves the existing review widgets into the hub
// (AI composer tabs approvals, workbench, proposal and variants; the Compare dock; the Variations, Quality and Evaluation
// dock contents, whose docks keep a "Moved to Review" placeholder as in MG-399; the Roles host; optionally the Analyze
// and History pages) and creates the one Timeline comparison panel (MG-445, not reachable before). Commands are the
// window's own actions found by object name.
//
// Join point for the Review page (MG-596): add the returned hub to the Review page and route Ctrl+5 to
// ReviewHub::showHistory(). Moving the Analyze and History pages is only done when `adoptPages` is set, because the
// Round 3 workspace stack shows them by pointer until the Review page replaces those workspaces.
#include <functional>
#include <memory>

class QSettings;
class QWidget;

namespace mg::gui {

class MainWindow;
class ReviewHub;

struct ReviewHubWiringOptions {
    bool adoptPages = false;  // move the Analyze and History pages (leaving placeholders in the workspace stack)
    // Opens the per-user settings the hub reads and stores ui/review/section in. Empty: the window's Studio shell
    // settings. The shell passes its own, because it builds the hub in its constructor, before
    // window->studioShell() is set (MG-600 follow-up 2026-12-02: the section was otherwise never stored).
    std::function<std::unique_ptr<QSettings>()> prefs;
};

ReviewHub* buildReviewHub(MainWindow* window, QWidget* parent, ReviewHubWiringOptions options = {});

}  // namespace mg::gui
