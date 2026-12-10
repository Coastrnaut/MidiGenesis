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
// MG-1073: "Side A" chooses the base version (default) or another stored candidate of the same task as side A; both
// side labels state which version each side is. The status adds "same notes as candidate <short hash>" when the opened
// candidate has the same notes as an earlier candidate of its task and base version (MG-1072 key).
#include <QString>
#include <QWidget>
#include <functional>

class QComboBox;
class QLabel;
class QPushButton;
class QTabWidget;

namespace mg::qt {
class MidiOutputService;
class TransportService;
}  // namespace mg::qt

namespace mg::ws {
class WorkspaceService;
}

namespace mg::gui {

class AbAuditionController;
class AbAuditionPanel;
class ComposerServicesProvider;
class WorkspacePanelHost;

class CompareDock : public QWidget {
    Q_OBJECT
public:
    using WorkspaceSource = std::function<ws::WorkspaceService*()>;
    CompareDock(WorkspaceSource workspace, qt::TransportService* transport, qt::MidiOutputService* midi, QWidget* parent = nullptr);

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
    QString sideLabelText() const;  // "A = base version, B = candidate <hash>" (also on the A/B page)
    QString statusText() const;

signals:
    void decisionsRequested();  // open the MG-507..510 Candidate decisions window

private:
    QWidget* panel(const char* id);
    void setStatus(const QString& text);

    WorkspaceSource workspace_;
    ComposerServicesProvider* provider_ = nullptr;
    AbAuditionController* ab_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    QPushButton* decisions_ = nullptr;
    QLabel* status_ = nullptr;
    QString current_;
    QString sideA_;  // "" = base version
    QComboBox* sideAChoice_ = nullptr;
    void fillSideAChoices();
};

}  // namespace mg::gui
