#pragma once
// MG-456 inline correction panel: for one stored candidate the person writes what to fix in a region of that
// candidate (bars, tracks, chosen notes, instruction text) and picks an offline correction (transpose, velocity,
// remove, lengthen). Request correction records the request, builds the correction on the candidate's music and stores
// it as a NEW child candidate of the same task; the original candidate stays exactly as it was. The lineage list
// shows every original -> correction link of the task. Locked notes are never touched and are named.
// Shown in the composer tabs (Correction).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <vector>

#include "midigenesis/orchestration/inline_correction.h"

class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class InlineCorrectionPanel : public QWidget {
    Q_OBJECT
public:
    explicit InlineCorrectionPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    bool setCandidate(const QString& recordHash);  // the parent; fills the tracks and the lineage
    void setChosenNotes(const std::vector<StableId>& ids);
    void setBars(int fromBar, int toBar);
    void setTracks(const QStringList& names);
    void setCorrection(orch::NativeCorrectionKind kind, int amount);
    void setInstructionText(const QString& text);
    bool requestCorrection();  // records the request and stores the child candidate
    QString lastChild() const { return lastChild_; }
    QStringList lineageLines() const;
    QString statusText() const;

private:
    void refreshLineage();

    ws::WorkspaceService* song_;
    QString parent_, lastChild_;
    std::vector<StableId> chosen_;
    orch::LoadedCandidate loaded_{};
    bool haveParent_ = false;
    QLabel* parentLabel_ = nullptr;
    QLineEdit* text_ = nullptr;
    QSpinBox* fromBar_ = nullptr;
    QSpinBox* toBar_ = nullptr;
    QListWidget* tracks_ = nullptr;
    QLabel* chosenLabel_ = nullptr;
    QComboBox* kind_ = nullptr;
    QSpinBox* amount_ = nullptr;
    QPushButton* request_ = nullptr;
    QListWidget* lineage_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
