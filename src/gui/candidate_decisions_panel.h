#pragma once
// Candidate decisions panel (MG-507..MG-510): the person's decisions on the assistants' saved candidates after comparing
// them. Every candidate version is a row described in words (branch, assistant role, provider and model label,
// status, content identity) so nothing depends on colour. MG-507: "Keep as alternative" (Alt+K) keeps the selected
// candidate as a named alternative under the suggested (editable) name; main is never changed and the origin of the new
// alternative is shown. MG-508: choose tracks and an inclusive bar range (optionally chords and sections), "Preview"
// (Alt+P) shows the exact result and every safety problem as text; "Accept part" (Alt+A) accepts exactly the previewed
// version on the person's active branch (the studio supplies the person's document bridge) and is disabled while the
// preview is unsafe. MG-509: "Reject" (Alt+R) records the person's rejection with the optional reason and keeps the music;
// "Restore" (Alt+Z) withdraws it; rows read "rejected"; the explicit options (restore, MG-389 cleanup eligibility and the
// exact plan) are shown as text - cleanup itself stays the confirmed MG-389 operation. MG-510: "Export" (Alt+X) writes the
// selected candidate as MIDI, WAV and/or a bundle with a manifest into the chosen folder under a free base name; the
// workspace is unchanged and nothing is ever overwritten; the written file names (no folders) are shown. Each action is a workspace call on the person's behalf; the list is re-read after each one.
// MG-1073: a row whose candidate has the same notes as an earlier candidate of the same task and base version (equal
// MG-1072 orch::distinctKey of the candidate versions, whole song, stable track ids) says "same notes as candidate
// <content hash of the earliest such candidate>" in its status; reads only.
#include <QString>
#include <QStringList>
#include <QWidget>

#include <functional>
#include <optional>
#include <vector>

#include "midigenesis/orchestration/candidate_store.h"
#include "midigenesis/orchestration/selective_acceptance.h"
#include "midigenesis/workspace/candidate_promotion.h"

class QCheckBox;
class QLabel;
class QListWidget;
class QSpinBox;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTreeWidget;

namespace mg::gui {

struct SeenVersion;  // changed_branch.h

// MG-1073: the earliest stored candidate of `record`'s task stored before `recordHash`, with the same base revision and
// a candidate version with the same notes (equal orch::distinctKey); nullopt when none or unreadable. Reads only.
std::optional<orch::StoredCandidate> earlierSameNotes(ws::WorkspaceService& song, const orch::CandidateRecord& record, const std::string& recordHash);

class CandidateDecisionsPanel : public QWidget {
    Q_OBJECT
public:
    explicit CandidateDecisionsPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);

    void refresh();
    int candidateCount() const;
    QStringList rowTexts() const;  // spoken text of every row, in order
    bool selectRow(int row);
    QString alternativeName() const;  // current (suggested or edited) name
    bool keepSelected();              // MG-507
    // MG-508: the person's bridge on the active branch (acceptance commits through it); null disables acceptance.
    void setPersonBridge(std::function<ws::DocumentBridge*()> bridge);
    // MG-4132 FR-007: stores the person's pending edits before Accept part writes the song; returns why they could not
    // be stored, and then nothing is accepted. Unset: nothing is pending.
    void setBeforeWrite(std::function<QString()> store) { beforeWrite_ = std::move(store); }
    bool setTrackChecked(const QString& trackName, bool checked);  // track list of the selected candidate
    void setBars(int from, int to);                                // 0/0 = whole song
    void setIncludeChords(bool on);
    bool previewSelected();  // MG-508: true when a preview was computed (safe or not)
    bool acceptPreviewed();  // MG-508
    // MG-3359: the current selection of the selected candidate joins the combination (at most orch::kMaxCombinedParts);
    // previewCombination shows the result of all parts on the active branch (overlaps named), acceptCombination stores
    // exactly that preview as one version. Nothing is saved before the accept.
    bool addPart();
    bool previewCombination();
    bool acceptCombination();
    void clearCombination();
    int combinationSize() const { return static_cast<int>(parts_.size()); }
    bool combinationSafe() const { return combined_ && combined_->safe(); }
    bool rejectSelected();   // MG-509
    bool restoreSelected();  // MG-509
    void setReason(const QString& reason);
    void setExportFolder(const QString& folder);  // MG-510
    void setExportFormats(bool midi, bool wav, bool bundle);
    bool exportSelected();
    bool previewSafe() const { return preview_ && preview_->safe(); }
    QString detailText() const;       // origin / preview / export details of the last action
    QString statusText() const;
    const std::vector<ws::CandidateVersion>& candidates() const { return candidates_; }

signals:
    void workspaceChanged();  // a branch or record was added (never main's music in MG-507), or MG-5370: a No to a changed branch

private:
    const ws::CandidateVersion* selected() const;
    bool previewAgain(const SeenVersion& seen);  // MG-5370
    void onSelectionChanged();
    void updateButtons();
    void fillTracks();
    void suggestExportName();
    void showOptions(const ws::RevisionId& candidate);
    bool selectedRejected() const;
    orch::AcceptanceSelection currentSelection() const;

    ws::WorkspaceService* song_;
    std::vector<ws::CandidateVersion> candidates_;
    QTreeWidget* list_ = nullptr;
    QLineEdit* name_ = nullptr;
    QPushButton* keep_ = nullptr;
    QListWidget* tracks_ = nullptr;
    QSpinBox* fromBar_ = nullptr;
    QSpinBox* toBar_ = nullptr;
    QCheckBox* chords_ = nullptr;
    QCheckBox* sections_ = nullptr;
    QPushButton* previewButton_ = nullptr;
    QPushButton* accept_ = nullptr;
    std::function<QString()> beforeWrite_;
    std::function<ws::DocumentBridge*()> bridge_;
    std::optional<orch::SelectivePreview> preview_;
    std::vector<orch::AcceptancePart> parts_;  // MG-3359
    std::optional<orch::CombinedPreview> combined_;
    QPushButton* addPart_ = nullptr;
    QPushButton* previewCombined_ = nullptr;
    QPushButton* acceptCombined_ = nullptr;
    QPushButton* clearParts_ = nullptr;
    QLineEdit* reason_ = nullptr;
    QPushButton* reject_ = nullptr;
    QPushButton* restore_ = nullptr;
    QCheckBox* exportMidi_ = nullptr;
    QCheckBox* exportWav_ = nullptr;
    QCheckBox* exportBundle_ = nullptr;
    QLineEdit* exportFolder_ = nullptr;
    QLineEdit* exportName_ = nullptr;
    QPushButton* export_ = nullptr;
    QPushButton* refresh_ = nullptr;
    QPlainTextEdit* detail_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
