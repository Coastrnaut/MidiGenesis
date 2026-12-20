#pragma once
// MG-443 region lock panel: lists every region lock with its exact range (bars and beats, ticks), tracks, protected
// kinds and reason, adds a lock from a section, a track range, a chord range, a note range or a free bar range (a reason
// is required) and removes the selected lock. Each change is one undo step through StudioDocument::apply; in a workspace
// it is one lock_change version, which only the person can make. explain() turns a refusal into the locks' reasons.
// Locks are shown with a lock glyph and text (no colour-only cue). Not docked yet (the studio shell hosts it later).
#include <QString>
#include <QStringList>
#include <QWidget>

#include "document.h"
#include "midigenesis/arrange/region_locks.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class RegionLockPanel : public QWidget {
    Q_OBJECT
public:
    explicit RegionLockPanel(StudioDocument* doc, QWidget* parent = nullptr);
    QStringList lockLines() const;
    QString statusText() const;
    bool addLock();                 // from the current form values
    bool removeSelected();
    // Readable explanation of lock violations reported by a refused change (e.g. "region:rl1").
    QString explain(const QStringList& violations) const;

private:
    void rebuild();
    void updateForm();

    StudioDocument* doc_;
    QListWidget* list_ = nullptr;
    QComboBox* scope_ = nullptr;
    QComboBox* section_ = nullptr;
    QSpinBox* startBar_ = nullptr;
    QSpinBox* endBar_ = nullptr;
    QComboBox* track_ = nullptr;
    QComboBox* aspect_ = nullptr;  // MG-1559
    QLineEdit* reason_ = nullptr;
    QPushButton* add_ = nullptr;
    QPushButton* remove_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
