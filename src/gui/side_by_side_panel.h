#pragma once
// MG-499 side-by-side roll: the base version (left/top, "Base:") and a stored candidate ("Candidate:") in two read-only
// layered rolls. Scrolling or zooming either roll moves the other to the same ticks and pitches; selecting notes in one
// selects the same stable note IDs in the other (notes only on one side are named, never guessed). Both rolls refuse
// every edit through a read-only sink (no song, candidate or workspace is written). "Promote candidate..." asks for an
// explicit confirmation and then emits promotionRequested(recordHash): the host's approval path (MG-454 inbox decision,
// the person's compare-and-commit) is the only way the candidate changes the song.
// Shown in the Compare candidates dock (Side by side tab).
#include <QString>
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/orchestration/candidate_note_diff.h"
#include "midigenesis/pianoroll/compare_sync.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class LayeredRollWidget;

class SideBySideRollPanel : public QWidget {
    Q_OBJECT
public:
    explicit SideBySideRollPanel(ws::WorkspaceService& song, QWidget* parent = nullptr);
    ~SideBySideRollPanel() override;
    bool showCandidate(const QString& recordHash);
    bool showSongs(const Composition& base, const Composition& candidate, const QString& baseLabel, const QString& candidateLabel);
    LayeredRollWidget* baseRoll() const { return base_; }
    LayeredRollWidget* candidateRoll() const { return cand_; }
    const Composition& baseSong() const { return baseSong_; }
    const Composition& candidateSong() const { return candSong_; }
    QString statusText() const;
    QString selectionText() const;
    int refusedEdits() const { return baseSink_.refused() + candSink_.refused(); }
    // Replaces the confirmation dialog (tests); returns true to confirm.
    void setConfirm(std::function<bool(const QString&)> confirm) { confirm_ = std::move(confirm); }
    void requestPromotion();

signals:
    void promotionRequested(const QString& recordHash);

private:
    bool present(Composition base, Composition cand, const QString& baseLabel, const QString& candLabel);
    void syncFrom(LayeredRollWidget* source, LayeredRollWidget* target);
    void selectionFrom(LayeredRollWidget* source, LayeredRollWidget* target);
    ws::WorkspaceService* song_;
    QString record_;
    Composition baseSong_, candSong_;
    std::shared_ptr<const roll::Scene> baseScene_, candScene_;
    roll::ReadOnlyEditSink baseSink_, candSink_;
    bool syncing_ = false;
    std::function<bool(const QString&)> confirm_;
    QLabel* baseLabel_ = nullptr;
    QLabel* candLabel_ = nullptr;
    LayeredRollWidget* base_ = nullptr;
    LayeredRollWidget* cand_ = nullptr;
    QLabel* selection_ = nullptr;
    QPushButton* promote_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
