#pragma once
// MG-453 region instruction panel: the person writes an instruction for a region - bars, tracks (all when none are
// ticked), the notes chosen in the editor (setChosenNotes), constraints and a role - and presses Show scope to see the
// exact payload scope (bars and ticks, tracks, notes included, notes and tracks left out, protected material, the song
// version) before anything could be sent. Save stores the instruction in the workspace (person only); typing stores
// nothing. Nothing here contacts a provider. Not docked yet (the studio shell hosts it later).
#include <QString>
#include <QStringList>
#include <QWidget>

#include <vector>

#include "midigenesis/orchestration/region_instructions.h"

class QComboBox;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

namespace mg::gui {

class RegionInstructionPanel : public QWidget {
    Q_OBJECT
public:
    RegionInstructionPanel(ws::WorkspaceService& song, QString branch = "main", QWidget* parent = nullptr);

    void reloadSong();                                  // re-read the branch head (tracks, bars)
    void setChosenNotes(const std::vector<StableId>& ids);  // from the editor's selection
    void setBars(int fromBar, int toBar);
    void setTracks(const QStringList& names);
    orch::RegionInstruction instruction() const;
    bool showScope();  // false when the instruction has problems (listed in the scope text)
    bool save();
    QString scopeText() const;
    QString statusText() const;
    QStringList savedLines() const;

private:
    void refreshSaved();

    ws::WorkspaceService* song_;
    QString branch_;
    std::vector<StableId> chosen_;
    QPlainTextEdit* text_ = nullptr;
    QSpinBox* fromBar_ = nullptr;
    QSpinBox* toBar_ = nullptr;
    QListWidget* tracks_ = nullptr;
    QLabel* chosenLabel_ = nullptr;
    QPushButton* clearNotes_ = nullptr;
    QPlainTextEdit* constraints_ = nullptr;
    QComboBox* role_ = nullptr;
    QPushButton* showScope_ = nullptr;
    QPlainTextEdit* scope_ = nullptr;
    QPushButton* save_ = nullptr;
    QListWidget* saved_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
