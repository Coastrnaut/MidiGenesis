#pragma once
// MG-1420 boundary cadence panel (read-only): every section end of the song with its label (closing, open, unknown),
// cadence subtype and key from the MG-1985 reading. Selecting a boundary shows its details and asks the window to go
// to the boundary's bar (barRequested, 1-based). Rebuilt from the document on every change; it never edits the song.
// Shown on the Arrange page as the Boundary cadences dock, beside the Harmony lane (MG-3030).
#include <QWidget>

#include "document.h"
#include "midigenesis/analysis/boundary_cadence.h"

class QListWidget;
class QPlainTextEdit;

namespace mg::gui {

class BoundaryCadencePanel : public QWidget {
    Q_OBJECT
public:
    explicit BoundaryCadencePanel(StudioDocument* doc, QWidget* parent = nullptr);
    int rowCount() const;
    bool selectBoundary(int row);
    QString detailText() const;

signals:
    void barRequested(int bar);

private:
    void rebuild();
    void rowChanged(int row);

    StudioDocument* doc_;
    analysis::BoundaryCadenceReport report_;
    QListWidget* list_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
};

}  // namespace mg::gui
