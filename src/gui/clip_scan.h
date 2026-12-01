#pragma once
// MG-534 clip scan: finds visible controls that are smaller than the room their content needs, so text or parts of a
// control are cut off (for example at 200% display scale or with a larger font). A control is clipped when it is
// narrower or lower than its minimum size hint; a text label that neither wraps nor elides is clipped when it is
// narrower than its text. Widgets inside item-view viewports are skipped (they scroll with the view), and so are hidden and zero-sized widgets.
// GUI layer only; reads widget geometry, changes nothing.
#include <QList>
#include <QSize>
#include <QString>

class QWidget;

namespace mg::gui {

struct ClipFinding {
    QString path;    // objectName chain from the root, e.g. "dockTracks/trackTable"
    QSize actual;    // logical pixels
    QSize needed;    // minimum size hint, or the text size for labels
    QString reason;  // "below minimum size" | "text wider than label"
};

QList<ClipFinding> clipFindings(QWidget* root);
int clipScannedCount(QWidget* root);  // number of controls the scan judged (for evidence)

}  // namespace mg::gui
