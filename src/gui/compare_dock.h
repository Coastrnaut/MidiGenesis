#pragma once
// Compare dock of the Studio 2.0 shell (follow-up of MG-511 after the MG-552..557 journeys): the candidate comparison
// panels of MG-497..MG-506 in one dock, opened with View > Compare candidates. Tabs, in this order: Candidates (MG-497
// browser), Differences (MG-498 labelled before/after diff), Side by side (MG-499), A/B (MG-500/501 audition), Metrics
// (MG-502), Notes (MG-503), Preferences (MG-504), Revision (MG-505, offline route; no provider sender is set here) and
// Ranking (MG-506). "Candidate decisions..." opens the existing MG-507..510 window (Edit > Candidate decisions...).
// Opening a candidate in the browser fills the diff, side-by-side, metrics, notes, preferences, revision and ranking
// views and loads the A/B pair (base version = A, candidate = B) into the studio's single transport through the MG-500
// controller (owner candidate_audition), so the song, an instrument preview and the A/B sides never play at once (both
// sides are stored versions, so they cannot go stale while shown). Panels are created when their tab is shown with a
// song workspace open (WorkspacePanelHost); nothing here writes the song or contacts a provider.
// MG-1382: the A/B tab can accept side B by keyboard: the exact result is worked out first (MG-508 preview of the whole
// candidate), one question names the candidate, the branch and the changes ("No" is the first choice), and only Yes
// adds one version through the person's bridge. Every other answer or refusal writes nothing. MG-5370: when another writer
// changed the branch after the studio last showed it, the question names the changed places first.
// MG-1384: the A/B tab also makes a fair pair (two offline candidates with the same recorded seed, track, bars and
// starting version that differ in one setting) and says for every loaded pair how each side was made.
// MG-1073: "Side A" chooses the base version (default) or another stored candidate of the same task as side A; both
// side labels state which version each side is. The status adds "same notes as candidate <short hash>" when the opened
// candidate has the same notes as an earlier candidate of its task and base version (MG-1072 key).
#include <QString>
#include <QWidget>
#include <functional>
#include <memory>

#include "midigenesis/core/result.h"

class QComboBox;
class QLabel;
class QMessageBox;
class QPushButton;
class QTabWidget;

namespace mg::qt {
class MidiOutputService;
class TransportService;
}  // namespace mg::qt

namespace mg::ws {
class DocumentBridge;
class WorkspaceService;
class WorkspaceStore;
}

namespace mg::gui {

class AbAuditionController;
class AbAuditionPanel;
class ComposerServicesProvider;
class FairPairPanel;
class WorkspacePanelHost;

class CompareDock : public QWidget {
    Q_OBJECT
public:
    // MG-4707: the provider of this dock's composer services (its journal takes the song's save tracker).
    ComposerServicesProvider* servicesProvider() const { return provider_; }
    using WorkspaceSource = std::function<ws::WorkspaceService*()>;
    CompareDock(WorkspaceSource workspace, qt::TransportService* transport, qt::MidiOutputService* midi, QWidget* parent = nullptr);

    // MG-4956: how a send in the Revision tab opens the song's store on its own thread, so that its answer is stored when
    // this dock or the song is closed first. Asked for before each send.
    using WorkerStore = std::function<Result<std::unique_ptr<ws::WorkspaceStore>>()>;
    void setWorkerStore(std::function<WorkerStore()> source) { workerStore_ = std::move(source); }
    QTabWidget* tabs() const { return tabs_; }
    AbAuditionController* abController() const { return ab_; }
    // Re-reads the stored candidates (called when the dock is shown).
    void refreshCandidates();
    // Fills every view with the candidate (MG-363 record hash) and loads the A/B pair. False with the reason in
    // statusText() when the candidate or its base cannot be read (nothing changes then).
    bool openCandidate(const QString& recordHash);
    QString currentCandidate() const { return current_; }
    // MG-1073: side A = the base version ("") or another stored candidate (record hash) of the opened candidate's task.
    // False with the reason in statusText() when nothing is opened or the candidate is not of the same task.
    bool setSideA(const QString& recordHashOrEmpty);
    QString sideA() const { return sideA_; }
    // MG-1382: the person's bridge to the open song's branch (null when there is none) and the yes or no question.
    using PersonBridge = std::function<ws::DocumentBridge*()>;
    using Confirmer = std::function<bool(const QString& question)>;
    void setPersonBridge(PersonBridge bridge);
    // Stores the person's unsaved edits; returns why when that failed (then nothing is accepted: accepting on top of
    // edits that are not stored could lose them), else an empty text.
    void setBeforeWrite(std::function<QString()> store) { beforeWrite_ = std::move(store); }
    void setConfirmer(Confirmer confirm) { confirm_ = std::move(confirm); }
    // The question as a window; "No" is the default and the Escape answer.
    static QMessageBox* acceptQuestion(const QString& question, QWidget* parent);
    // Shows it; true only for Yes. False when `parent` was closed meanwhile (MG-5370: also for Accept part).
    static bool askAccept(const QString& question, QWidget* parent);
    // Accepts the opened candidate (side B) after the question; returns the outcome sentence (empty when this dock was
    // closed while the question was open; nothing was changed then).
    QString acceptOpened();
    AbAuditionPanel* abPanel() const { return abPanel_; }
    // MG-1384: makes the pair that the fair pair controls ask for and loads it as A and B. False with the reason in the
    // controls' status; the song is never changed.
    bool makeFairPair();
    FairPairPanel* fairPanel() const { return fair_; }
    QString sideLabelText() const;  // "A = base version, B = candidate <hash>" (also on the A/B page)
    QString statusText() const;

signals:
    void workspaceChanged();    // MG-1382: an acceptance added a version, or (MG-5370) another writer did and the person said no
    void decisionsRequested();  // open the MG-507..510 Candidate decisions window
    void draftOpenRequested(const QString& branch);  // MG-3853: the browser's "Open as draft" (the host switches branch)

private:
    QWidget* panel(const char* id);
    void setStatus(const QString& text);

    WorkspaceSource workspace_;
    std::function<WorkerStore()> workerStore_;
    ComposerServicesProvider* provider_ = nullptr;
    AbAuditionController* ab_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QPushButton* decisions_ = nullptr;
    QLabel* status_ = nullptr;
    QString current_;
    QString sideA_;  // "" = base version
    QComboBox* sideAChoice_ = nullptr;
    void fillSideAChoices();
    void updateAcceptState();  // MG-1382
    AbAuditionPanel* abPanel_ = nullptr;
    void refreshFairInputs();  // MG-1384
    void showOrigins();
    QString branchName() const;
    FairPairPanel* fair_ = nullptr;
    PersonBridge bridge_;
    std::function<QString()> beforeWrite_;
    Confirmer confirm_;
};

}  // namespace mg::gui
