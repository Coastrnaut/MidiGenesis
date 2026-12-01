#pragma once
// MG-440 motif lane panel (read-only): stored motifs with their recorded lineage and every occurrence with its relation
// in words (unknowns labelled), filterable by motif. Selecting an occurrence reports its exact track and time range so
// the timeline or piano roll can show it. Rebuilt from the document on every change; it never edits the song. Not
// docked yet.
#include <QWidget>

#include "document.h"
#include "midigenesis/arrange/motif_lane.h"

class QComboBox;
class QListWidget;
class QPlainTextEdit;

namespace mg::gui {

class MotifLanePanel : public QWidget {
    Q_OBJECT
public:
    explicit MotifLanePanel(StudioDocument* doc, QWidget* parent = nullptr);
    QString laneText() const;

signals:
    void occurrenceActivated(quint64 trackId, qint64 begin, qint64 end);

private:
    void rebuild();
    void fillList();
    void rowChanged(int row);

    StudioDocument* doc_;
    arrange::MotifLane lane_;
    QComboBox* filter_ = nullptr;
    QListWidget* list_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
};

}  // namespace mg::gui
