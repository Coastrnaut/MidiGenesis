#pragma once
// MG-536 follow-up (Round 4 integration): keeps the status bar legible at large text sizes. Status-bar controls that opt
// in (AI activity, AI connection status, AI settings) switch to a short text, one at a time (setStatusBarCompactRank), while the permanent status-bar
// widgets do not fit the bar at their full width; the full text stays in the tooltip and the accessible description, so nothing
// is hidden from screen readers or on hover, and the save status and transport status keep the room they need. The
// check runs again when the bar is resized or shown, its font changes, or an opted-in control's text changes.
// MG-5359: while the bar shows a notice (its message), the fit also keeps room for it, at most half of the bar. When the short
// texts are not enough, status labels that opted in (setStatusBarStepsAside) step aside: width 0, still reachable with Tab and
// for a screen reader. They are back when the notice ends, after ten seconds, or with the keyboard focus.
#include <QString>

class QStatusBar;
class QWidget;

namespace mg::gui {

// `control` is a QLabel or a QAbstractButton inside a status bar. Sets the full and the compact text, keeps the full
// text as tooltip and accessible description, and re-checks the fit.
void setStatusBarTexts(QWidget* control, const QString& full, const QString& compact);
// For a label whose text is its spoken name (MG-529 label policy, e.g. the transport status): tooltip and description
// are left alone; while the compact text shows, the full text becomes the accessible name (cleared again afterwards).
void setStatusBarSpokenTexts(QWidget* control, const QString& full, const QString& compact);
// The order in which a crowded bar switches its controls to their short texts, one at a time until the bar fits: lower
// ranks first (default 0), equal ranks in creation order.
void setStatusBarCompactRank(QWidget* control, int rank);
// Lets a label step aside for a notice: lower ranks first; a negative rank ends it. Labels without a call never do.
void setStatusBarStepsAside(QWidget* control, int rank);
// True while the label is aside for a notice.
bool statusBarAside(const QWidget* control);
// How long labels may be aside for one notice; ten seconds when not called.
void setStatusBarNoticeTime(QStatusBar* bar, int ms);
// True while the bar shows a compact text.
bool statusBarCompact(const QStatusBar* bar);
// Installs the fit check on `bar` (once; later calls do nothing).
void installStatusBarFit(QStatusBar* bar);

}  // namespace mg::gui
