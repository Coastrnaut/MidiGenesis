#pragma once
// MG-439 harmony lane panel: the song's chords and key changes listed by bar and beat (screen-reader readable), with an
// inspector that previews an edit and commits exactly that as one undo step (StudioDocument::apply, MG-327 seam).
// Selecting a chord captures a ChordRef; any document change rebuilds the lane and drops the pending preview, so a
// stale reference can never be committed. Shown on the Arrange page as the Harmony lane dock.
#include <QWidget>

#include <optional>
#include <string>

#include "document.h"
#include "midigenesis/arrange/harmony_lane.h"

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class HarmonyLanePanel : public QWidget {
    Q_OBJECT
public:
    explicit HarmonyLanePanel(StudioDocument* doc, QWidget* parent = nullptr);
    bool preview();
    bool commit();
    bool hasValidPreview() const { return pending_.has_value(); }
    arrange::HarmonyEdit currentEdit() const;
    QString laneText() const;
    QString summaryText() const;
    QString statusText() const;

private:
    void rebuild();
    void selectionChanged();
    void updateControls();

    StudioDocument* doc_;
    arrange::HarmonyLane lane_;
    std::optional<arrange::ChordRef> selected_;
    QListWidget* list_ = nullptr;
    QComboBox* kind_ = nullptr;
    QLineEdit* symbol_ = nullptr;
    QSpinBox* bar_ = nullptr;
    QSpinBox* beat_ = nullptr;
    QSpinBox* length_ = nullptr;
    QCheckBox* lock_ = nullptr;
    QComboBox* tonic_ = nullptr;
    QComboBox* scale_ = nullptr;
    QPushButton* preview_ = nullptr;
    QPushButton* commit_ = nullptr;
    QPlainTextEdit* summary_ = nullptr;
    QLabel* status_ = nullptr;
    struct Pending {
        arrange::HarmonyEdit edit;
        std::string fingerprint;
        QString label;
    };
    std::optional<Pending> pending_;
    bool committing_ = false;
};

}  // namespace mg::gui
