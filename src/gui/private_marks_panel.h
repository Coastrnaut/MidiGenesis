#pragma once
// MG-4341: Edit > Private parts... The person marks a track, bars, a section or the whole song as private, sees the present marks in
// words, and takes one away after a question whose preset answer keeps it. A mark is one step of the song, stored at once. Contract:
// specs/4303-mg-4303-private-marks/contracts/private-marks.md. Tab order: what, tracks, section, first bar, last bar, Mark, list,
// Remove, Settle, Open to AI (only for a restored copy that is closed to AI), Close. Offline, no provider.
#include <QDialog>

#include "midigenesis/core/private_marks.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class StudioDocument;
class PrivateLine;

class PrivateMarksDialog : public QDialog {
    Q_OBJECT
public:
    // `track`: chosen at the start (0: the first). Bars [startBar, endBar) from 0: the bars chosen in the window, none when equal.
    PrivateMarksDialog(StudioDocument* doc, StableId track, int startBar, int endBar, QWidget* parent = nullptr);
    QComboBox* kindBox() const { return kind_; }
    QListWidget* tracksBox() const { return tracks_; }
    QComboBox* sectionBox() const { return section_; }
    QSpinBox* firstBarBox() const { return first_; }
    QSpinBox* lastBarBox() const { return last_; }
    QPushButton* markButton() const { return mark_; }
    QListWidget* marksList() const { return list_; }
    QPushButton* removeButton() const { return remove_; }
    QPushButton* settleButton() const { return settle_; }
    QPushButton* openCopyButton() const { return openCopy_; }
    QLabel* stateLabel() const;
    QLabel* noticeLabel() const { return notice_; }

private:
    void refresh();
    void kindChanged();
    void mark();
    void removeChosen();
    void settle();
    void openCopy();
    std::vector<StableId> chosenTracks() const;

    StudioDocument* doc_;
    PrivateLine* state_;
    QComboBox* kind_;
    QListWidget* tracks_;
    QComboBox* section_;
    QSpinBox* first_;
    QSpinBox* last_;
    QPushButton* mark_;
    QListWidget* list_;
    QPushButton* remove_;
    QPushButton* settle_;
    QPushButton* openCopy_;
    QPushButton* close_;
    QLabel* notice_;
    QLabel* status_;
};

}  // namespace mg::gui
