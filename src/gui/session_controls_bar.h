#pragma once
// MG-459 session controls bar: Start, Pause, Resume, Cancel and Save & close for a durable song session, with the
// session's truthful state in words (status, actual task counts by state, requests waiting for the person) and, for
// every control that is not available, the reason (tooltip and accessible description). Every control goes through
// mg::orch::SessionControls (the existing MG-369/370/371 authorities). Cancel asks for confirmation (replaceable).
// Reopening a project calls reopen(): the restart rule only - nothing is sent, nothing starts until the person resumes.
// No database access here; this bar never contacts a provider.
// Follow-up (MG-369 after the MG-557 journey): "Promote draft..." is the person's explicit promotion of the session's
// draft branch into main (autonomous and collaborative sessions). It is shown only when the host sets a promoter
// (the shell does, through the MG-368/369 mode authorities), asks for confirmation and states the result in words.
#include <QSize>
#include <QWidget>
#include <functional>
#include <optional>
#include <vector>

#include <QPointer>

#include "resume_choice.h"

#include "midigenesis/orchestration/session_controls.h"

class QLabel;
class QPushButton;

namespace mg::gui {

class ComposerSessionService;

class SessionControlsBar : public QWidget {
    Q_OBJECT
public:
    using Confirmer = std::function<bool(const QString& question)>;
    // Promotes the session's draft into main for the person; returns what happened in words or the refusal.
    using Promoter = std::function<mg::Result<QString>(const mg::ws::SessionId& session)>;
    explicit SessionControlsBar(mg::orch::SessionControls& controls, QWidget* parent = nullptr);

    void setSession(const mg::ws::SessionId& session);
    // MG-4749: the composer's run. While it goes on, the bar names it, and Pause, Resume, Cancel run and Save & close act on
    // it first and on its saved session second. `songOpen`: false once the song of `controls` is no longer the open one;
    // then the bar does nothing more.
    void setRun(ComposerSessionService* run, std::function<bool()> songOpen);
    void setConfirmer(Confirmer c) {  // replaces the Cancel run and Promote draft confirmations
        confirm_ = c;
        promoteConfirm_ = std::move(c);
    }
    void setPromoter(Promoter p);
    // MG-4704 FR-011: the promoter asks this when musical findings hold the draft; No is the default answer.
    bool askFindings(const QStringList& findings);
    // MG-5308: the promoter asks this when main changed after the window last showed it; No is the default answer. Empty: the change
    // can't be named. A promoter that ends because of a No returns kMainChanged; its text is then the whole reason.
    bool askMainChanged(const QStringList& places);
    static constexpr const char* kMainChanged = "studio.promote.main_changed";
    // MG-4387: asked first by Pause and by Save & close: the host stores what was typed. Returns the sentence that says why
    // it isn't stored yet, or nothing. It is added to the message of the action and never stops the action.
    using TypedTextKeeper = std::function<QString()>;
    void setTypedTextKeeper(TypedTextKeeper k) { keepTyped_ = std::move(k); }
    // MG-4737: called before the question. The text is what the person should know, added to the question (empty: nothing to say). An
    // error is shown and nothing is asked. The host promotes exactly the versions that this text was made for, or refuses.
    struct Notes {
        QString below;            // text under the question
        bool editsSaved = false;  // MG-4931: waiting edits were saved for the question
    };
    using PromotionNotes = std::function<mg::Result<Notes>(const mg::ws::SessionId& session)>;
    void setPromotionNotes(PromotionNotes n) { promotionNotes_ = std::move(n); }
    // MG-3940: with an items source, Resume first shows the resume choice (one thumbnail per resumable task, sized for
    // the available screen, a legend of the marks drawn). The screen source and the chooser are test seams (defaults:
    // the screen the bar is on, read once when the choice opens; exec() == Accepted).
    // A source that can't read the saved session gives its error: the bar says so and nothing resumes.
    using ResumeItemsSource = std::function<mg::Result<std::vector<ResumeItem>>(const mg::ws::SessionId& session)>;
    using AvailableScreenSource = std::function<std::optional<QSize>()>;
    using ResumeChooser = std::function<bool(ResumeChoiceDialog& choice)>;
    void setResumeItemsSource(ResumeItemsSource s) { items_ = std::move(s); }
    bool hasResumeItemsSource() const { return static_cast<bool>(items_); }
    void setAvailableScreenSource(AvailableScreenSource s) { screen_ = std::move(s); }
    void setResumeChooser(ResumeChooser c) { chooser_ = std::move(c); }
    void refresh();
    // After the project was opened again (restart rule only; never dispatches).
    bool reopen();

    bool start();
    bool pause();
    bool resume();
    bool cancel();
    bool saveAndClose();
    // MG-4749: the song was opened again. A run that was started before and has no running task is shown as waiting for Resume.
    void openedAgain();
    void closeRefused();  // MG-4405: the window that closeRequested asked to close stayed open
    bool promote();

    QString statusText() const;
    QString countsText() const;
    std::optional<mg::orch::SessionControlState> lastState() const { return state_; }

signals:
    void stateChanged();
    void closeRequested();  // after a successful save & close: the host closes its window

private:
    void showState(const mg::orch::SessionControlState& s);
    // `unread`: the ending of a refusal because the records can be read only in part (MG-5313).
    bool finish(const mg::Result<mg::orch::SessionControlState>& r, const QString& done, const QString& unread = {});
    void setStatus(const QString& text);
    // MG-4749
    void runUpdated();
    bool leftSong();  // true: another song is open, and the bar says so
    bool runGoing() const;
    void showRun();
    void allow(QPushButton* b, const QString& unavailable);  // empty: available
    QString storeRunPause(const mg::ws::SessionId& session);  // what could not be stored, or empty
    bool pauseRun();
    bool resumeRun();
    bool cancelRun();
    bool closeWithRun();
    QString keepTyped() const { return keepTyped_ ? keepTyped_() : QString(); }  // MG-4387
    void addToStatus(const QString& sentence);

    mg::orch::SessionControls& controls_;
    std::optional<mg::ws::SessionId> session_;
    std::optional<mg::orch::SessionControlState> state_;
    QPointer<ComposerSessionService> run_;  // MG-4749
    std::function<bool()> songOpen_;
    std::optional<mg::ws::SessionId> runSession_;  // the going run's session, when it can be read
    QString shownRun_, stoppedRun_, storeNote_;
    Confirmer confirm_;
    Promoter promoter_;
    PromotionNotes promotionNotes_;
    Confirmer promoteConfirm_;
    TypedTextKeeper keepTyped_;    // MG-4387
    ResumeItemsSource items_;      // MG-3940
    AvailableScreenSource screen_;
    ResumeChooser chooser_;
    QPushButton* start_ = nullptr;
    QPushButton* pause_ = nullptr;
    QPushButton* resume_ = nullptr;
    QPushButton* cancel_ = nullptr;
    QPushButton* close_ = nullptr;
    QPushButton* promote_ = nullptr;
    QLabel* counts_ = nullptr;
    QLabel* status_ = nullptr;
};

}  // namespace mg::gui
