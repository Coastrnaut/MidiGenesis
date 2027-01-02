#include "session_controls_bar.h"
#include "changed_branch.h"

#include "composer_session.h"
#include "promotion_notice.h"
#include "midigenesis/orchestration/collaborative_mode.h"  // kPromotedUnrecordedCode

#include <QGuiApplication>
#include <QHBoxLayout>
#include <QScreen>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

namespace mg::gui {

namespace {

void name(QWidget* w, const QString& accessible, const QString& description) {
    w->setAccessibleName(accessible);
    w->setAccessibleDescription(description);
}

}  // namespace

SessionControlsBar::SessionControlsBar(mg::orch::SessionControls& controls, QWidget* parent) : QWidget(parent), controls_(controls) {
    setObjectName("sessionControlsBar");
    setAccessibleName(tr("Session controls"));
    auto* layout = new QVBoxLayout(this);
    auto* row = new QHBoxLayout;
    start_ = new QPushButton(tr("&Start"), this);
    start_->setObjectName(QStringLiteral("sessionStart"));
    name(start_, tr("Start run"), tr("Start the run of this session"));
    pause_ = new QPushButton(tr("&Pause"), this);
    pause_->setObjectName(QStringLiteral("sessionPause"));
    name(pause_, tr("Pause run"), tr("No new task starts; running tasks finish their current step"));
    resume_ = new QPushButton(tr("Res&ume"), this);
    resume_->setObjectName(QStringLiteral("sessionResume"));
    name(resume_, tr("Resume run"), tr("Continue from the saved records; finished work is never run again"));
    cancel_ = new QPushButton(tr("&Cancel run"), this);
    cancel_->setObjectName(QStringLiteral("sessionCancel"));
    name(cancel_, tr("Cancel run"), tr("Stop the run; finished results and candidates are kept"));
    close_ = new QPushButton(tr("Save && c&lose"), this);
    close_->setObjectName(QStringLiteral("sessionSaveClose"));
    name(close_, tr("Save and close"), tr("Pause new work, record what is still open and close the studio"));
    promote_ = new QPushButton(tr("Pro&mote draft..."), this);
    promote_->setObjectName(QStringLiteral("sessionPromote"));
    name(promote_, tr("Promote draft"), tr("Merge the session's draft into main as one new version; you decide, main changes only now"));
    promote_->setVisible(false);  // shown when the host can promote (setPromoter)
    for (QPushButton* b : {start_, pause_, resume_, cancel_, close_, promote_}) row->addWidget(b);
    layout->addLayout(row);
    counts_ = new QLabel(this);
    counts_->setWordWrap(true);
    counts_->setObjectName(QStringLiteral("sessionCounts"));
    name(counts_, tr("Task counts"), tr("Actual number of tasks in each state"));
    layout->addWidget(counts_);
    status_ = new QLabel(this);
    status_->setWordWrap(true);
    status_->setObjectName(QStringLiteral("sessionStatus"));
    name(status_, tr("Session status"), tr("What happened last"));
    layout->addWidget(status_);
    setTabOrder(start_, pause_);
    setTabOrder(pause_, resume_);
    setTabOrder(resume_, cancel_);
    setTabOrder(cancel_, close_);
    setTabOrder(close_, promote_);

    confirm_ = [this](const QString& q) {
        return QMessageBox::question(this, tr("Cancel run"), q, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };
    promoteConfirm_ = [this](const QString& q) {
        return QMessageBox::question(this, tr("Promote draft"), q, QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes;
    };
    connect(start_, &QPushButton::clicked, this, [this] { start(); });
    connect(pause_, &QPushButton::clicked, this, [this] { pause(); });
    connect(resume_, &QPushButton::clicked, this, [this] { resume(); });
    connect(cancel_, &QPushButton::clicked, this, [this] { cancel(); });
    connect(close_, &QPushButton::clicked, this, [this] { saveAndClose(); });
    connect(promote_, &QPushButton::clicked, this, [this] { promote(); });
    for (QPushButton* b : {start_, pause_, resume_, cancel_, close_, promote_}) b->setEnabled(false);
    setStatus(tr("No session chosen."));
}

void SessionControlsBar::setSession(const mg::ws::SessionId& session) {
    session_ = session;
    stoppedRun_.clear();
    refresh();
}

void SessionControlsBar::setRun(ComposerSessionService* run, std::function<bool()> songOpen) {
    run_ = run;
    songOpen_ = std::move(songOpen);
    if (run_) connect(run_, &ComposerSessionService::updated, this, &SessionControlsBar::runUpdated);
    runUpdated();
}

void SessionControlsBar::runUpdated() {
    if (runGoing() || !shownRun_.isEmpty()) refresh();
}

bool SessionControlsBar::runGoing() const { return run_ && run_->runGoing(); }

void SessionControlsBar::allow(QPushButton* b, const QString& unavailable) {
    const QString why = unavailable.isEmpty() ? QString() : tr("Not available: %1").arg(unavailable);
    b->setEnabled(why.isEmpty());
    b->setToolTip(why);
    b->setProperty("unavailableReason", why);
}

// MG-4749: the run that is going, whichever session this tab showed before.
void SessionControlsBar::showRun() {
    shownRun_ = run_->runId();
    runSession_.reset();
    if (const auto sid = run_->runSession()) {
        if (auto s = controls_.state(*sid); s.ok()) {
            session_ = runSession_ = sid;
            showState(s.value());
        }
    }
    if (!runSession_) {
        counts_->clear();
        allow(promote_, tr("this run has no saved session"));
    }
    const bool stopped = stoppedRun_ == shownRun_;
    const QString stopping = stopped ? tr("the run was cancelled") : QString();
    const bool paused = run_->isPaused();
    allow(start_, tr("the run is already working"));
    allow(pause_, stopped ? stopping : paused ? tr("the run is paused") : QString());
    allow(resume_, stopped ? stopping : paused ? QString() : tr("the run is not paused"));
    allow(cancel_, stopping);
    allow(close_, {});
    // Cancelled is said only once nothing is under way; until then the run's own text says what it waits for.
    const QString text = stopped && !run_->requestInFlight() ? tr("Run cancelled.") : run_->statusText();
    setStatus(tr("This run is working now: %1.").arg(run_->runName()) + QLatin1Char(' ') + text + storeNote_);
    emit stateChanged();
}

bool SessionControlsBar::leftSong() {
    if (!songOpen_ || songOpen_()) return false;
    shownRun_.clear();
    for (QPushButton* b : {start_, pause_, resume_, cancel_, close_, promote_}) allow(b, tr("another song is open"));
    setStatus(tr("Another song is open. Choose this tab again to see its session."));
    return true;
}

void SessionControlsBar::refresh() {
    if (leftSong()) return;
    if (runGoing()) return showRun();
    if (run_ && run_->endNotToldYet()) return;  // its text still speaks of the run; updated() comes next
    QString ended;  // the run that this bar showed is over
    if (run_ && !stoppedRun_.isEmpty() && stoppedRun_ == run_->runId())
        ended = tr("Run cancelled.") + QLatin1Char(' ') + run_->statusText() + storeNote_ + QLatin1Char(' ');
    else if (run_ && !shownRun_.isEmpty())
        ended = run_->statusText() + storeNote_ + QLatin1Char(' ');
    if (!shownRun_.isEmpty() && !session_)
        for (QPushButton* b : {start_, pause_, resume_, cancel_, close_, promote_}) allow(b, tr("no session is chosen"));
    shownRun_.clear();
    if (!session_) {
        if (!ended.isEmpty()) setStatus(ended.trimmed());
        return;
    }
    auto s = controls_.state(*session_);
    if (!s.ok()) {
        setStatus(tr("The session could not be read: %1").arg(QString::fromStdString(s.error().message)));
        return;
    }
    showState(s.value());
    setStatus(ended + QString::fromStdString(mg::orch::sessionStatusText(s.value())));
}

void SessionControlsBar::showState(const mg::orch::SessionControlState& s) {
    state_ = s;
    counts_->setText(tr("Tasks: %1").arg(QString::fromStdString(mg::orch::taskCountsText(s))));
    counts_->setAccessibleDescription(counts_->text());
    const std::pair<mg::orch::SessionControl, QPushButton*> map[] = {{mg::orch::SessionControl::Start, start_},
                                                                    {mg::orch::SessionControl::Pause, pause_},
                                                                    {mg::orch::SessionControl::Resume, resume_},
                                                                    {mg::orch::SessionControl::Cancel, cancel_},
                                                                    {mg::orch::SessionControl::SaveClose, close_}};
    for (const auto& [c, b] : map) {
        const auto& a = s.control(c);
        allow(b, a.available ? QString() : QString::fromStdString(a.reason));
    }
    // The person may promote while the session is open; a closed session's draft is merged with Edit > Merge from
    // branch (the mode authority refuses a closed session and the reason is shown).
    promote_->setEnabled(promoter_ != nullptr);
    emit stateChanged();
}

void SessionControlsBar::setStatus(const QString& text) {
    status_->setText(text);
    status_->setAccessibleDescription(text);
}

void SessionControlsBar::addToStatus(const QString& sentence) {
    if (!sentence.isEmpty()) setStatus(status_->text() + QLatin1Char(' ') + sentence);
}

bool SessionControlsBar::finish(const mg::Result<mg::orch::SessionControlState>& r, const QString& done, const QString& unread) {
    if (!r.ok()) {
        refresh();  // first: it writes the state's own sentence
        const QString why = tr("Not done: %1").arg(QString::fromStdString(r.error().message));
        setStatus(r.error().code == mg::ws::kPartReadCode && !unread.isEmpty() ? why + QStringLiteral(". ") + unread : why);
        return false;
    }
    showState(r.value());
    setStatus(done + QLatin1Char(' ') + QString::fromStdString(mg::orch::sessionStatusText(r.value())));
    return true;
}

void SessionControlsBar::setPromoter(Promoter p) {
    promoter_ = std::move(p);
    promote_->setVisible(promoter_ != nullptr);
    promote_->setEnabled(promoter_ != nullptr && session_.has_value());
}

// MG-4749: the saved session is marked paused too, so that nothing goes on after a restart.
QString SessionControlsBar::storeRunPause(const mg::ws::SessionId& session) {
    const auto actor = mg::orch::TaskActor::user();
    auto s = controls_.noteRun(session, actor);
    if (s.ok()) s = controls_.pause(session, actor);
    return s.ok() ? QString() : QString::fromStdString(s.error().message);
}

bool SessionControlsBar::pauseRun() {
    storeNote_.clear();
    if (!run_->holdSends()) {
        refresh();
        return false;
    }
    const QString notKept = keepTyped();  // MG-4387: after the hold, which comes first, and before the record of the pause
    if (runSession_)
        if (const QString why = storeRunPause(*runSession_); !why.isEmpty())
            storeNote_ = QLatin1Char(' ') + tr("The pause could not be saved: %1.").arg(why);
    if (!notKept.isEmpty()) storeNote_ += QLatin1Char(' ') + notKept;
    (void)run_->pause();  // shown only now: the pause is stored, or the text says that it is not
    refresh();
    return true;
}

bool SessionControlsBar::resumeRun() {
    storeNote_.clear();
    if (const QString why = run_->resumeRefusal(); !why.isEmpty()) {
        refresh();
        setStatus(why);
        return false;
    }
    if (runSession_) {  // the stored pause first: while it stands the run may send nothing
        const bool asksModel = run_->asksModel();
        auto s = controls_.state(*runSession_);
        if (s.ok() && s.value().control(mg::orch::SessionControl::Resume).available) s = controls_.resume(*runSession_, mg::orch::TaskActor::user(), asksModel);
        else if (s.ok() && asksModel)  // MG-5313: the stored pause itself may stand in the part that can't be read
            if (const auto whole = controls_.readWhole(*runSession_); !whole.ok()) s = whole.error();
        if (!s.ok()) {
            refresh();
            const QString why = tr("Not done: %1").arg(QString::fromStdString(s.error().message));
            setStatus(s.error().code == mg::ws::kPartReadCode ? why + tr(". The run stays paused. Nothing more was sent.") : why);  // MG-5313 (owner wording, draft)
            return false;
        }
    }
    const bool resumed = run_->resumePaused();
    refresh();
    return resumed;
}

bool SessionControlsBar::cancelRun() {
    const QString run = run_->runId();
    if (confirm_ && !confirm_(tr("Cancel %1, which is working now? Finished results and candidates are kept. Answers of a role that is not finished are lost, and this run can't be resumed.")
                                  .arg(run_->runName())))
        return false;
    if (leftSong()) return false;
    if (!runGoing() || run_->runId() != run) {  // the question was open for a while
        refresh();
        setStatus(tr("Nothing was cancelled: that run had ended."));
        return false;
    }
    stoppedRun_ = run;
    storeNote_.clear();
    const auto session = runSession_;
    run_->cancel();  // the run first: a song file that cannot be written never lets it go on
    if (session) {
        auto s = controls_.state(*session);
        if (s.ok() && s.value().control(mg::orch::SessionControl::Cancel).available) s = controls_.cancel(*session, mg::orch::TaskActor::user());
        if (!s.ok())
            storeNote_ = QLatin1Char(' ') + tr("Nothing more is sent, but the saved session could not be marked cancelled: %1.")
                                                .arg(QString::fromStdString(s.error().message));
    }
    refresh();
    return true;
}

bool SessionControlsBar::closeWithRun() {
    storeNote_.clear();
    (void)run_->holdSends();  // false: it is being stopped already
    const QString notKept = keepTyped();  // MG-4387
    if (runSession_) {
        const auto r = controls_.saveAndClose(*runSession_, mg::orch::TaskActor::user());
        (void)run_->pause();
        refresh();
        if (!r.ok()) {
            setStatus(tr("Not closed: %1").arg(QString::fromStdString(r.error().message)) + QLatin1Char(' ') + tr("The run is paused; Resume goes on."));
            addToStatus(notKept);
            return false;
        }
        setStatus(tr("Saved. The studio closes now."));
    } else {
        (void)run_->pause();
        refresh();
        setStatus(tr("The studio saves the song and closes now."));
    }
    addToStatus(notKept);
    emit closeRequested();
    return true;
}

bool SessionControlsBar::promote() {
    if (leftSong()) return false;
    if (!session_ || !promoter_) {
        setStatus(tr("Not promoted: no session chosen."));
        return false;
    }
    const mg::Result<Notes> notes = promotionNotes_ ? promotionNotes_(*session_) : mg::Result<Notes>(Notes{});
    if (!notes.ok()) {
        const QString why = QString::fromStdString(notes.error().message);
        setStatus(notes.error().code == "ws.edits.saved" ? tr("Not promoted: %1").arg(why) : tr("Not promoted: %1. Main is unchanged.").arg(why));
        return false;
    }
    const bool yes = !promoteConfirm_ || promoteConfirm_(tr("Promote the session's draft into main? The draft's changes are merged into main; edits made on "
                                             "main since the draft started are kept, and conflicting changes stop the promotion. "
                                             "The draft and its history are kept.") + notes.value().below);
    const bool saved = notes.value().editsSaved;
    if (!yes) {
        setStatus(saved ? tr("Not promoted. %1").arg(savedEditsStay()) : tr("Not promoted; main is unchanged."));
        return false;
    }
    auto r = promoter_(*session_);
    if (!r.ok()) {
        refresh();
        const QString why = QString::fromStdString(r.error().message);
        // Research sweep AC-1 (owner wording, draft): "unchanged" only when nothing was committed.
        if (r.error().code == mg::orch::kPromotedUnrecordedCode)
            setStatus(tr("Promoted, but not recorded: %1.").arg(why));
        else if (r.error().code == kMainChanged)  // "Main is unchanged" would contradict the question
            setStatus(tr("Not promoted: %1").arg(why) + (saved ? QLatin1Char(' ') + savedEditsKept() : QString()));  // MG-4931
        else if (r.error().code == "ws.service.stale")  // MG-4737: main itself may have changed, so nothing is said about it
            setStatus(tr("Not promoted: %1.").arg(why) + (saved ? QLatin1Char(' ') + savedEditsKept() : QString()));
        else if (saved)
            setStatus(tr("Not promoted: %1. %2").arg(why, savedEditsStay()));
        else
            setStatus(tr("Not promoted: %1. Main is unchanged.").arg(why));
        return false;
    }
    refresh();
    setStatus(tr("Promoted: %1").arg(r.value()));
    return true;
}

// Owner wording, draft (MG-5308).
bool SessionControlsBar::askMainChanged(const QStringList& places) {
    const QString what = places.isEmpty() ? tr("Main changed since this window last showed it. What changed can't be named.")
                                          : tr("Main changed since this window last showed it:\n\n%1").arg(firstPlaces(places).join(QLatin1Char('\n')));
    return promoteConfirm_ && promoteConfirm_(what + QStringLiteral("\n\n") +
                                              tr("The draft is merged into main as it is now; conflicting changes still stop the promotion. "
                                                 "Your yes is for this version of main only.\n\nPromote the draft anyway?"));
}

// Owner wording, draft (MG-4704 FR-011).
bool SessionControlsBar::askFindings(const QStringList& findings) {
    const QStringList shown = firstPlaces(findings);
    const QString q = tr("With this draft, main gets %1 place(s) that may sound wrong and that it does not have now:\n\n%2\n\n"
                         "If you say yes, they go into main as they are. Nothing checks how they sound, and a later promotion does not name "
                         "them again. Your yes is for these places in this version of the draft only.\n\nPromote the draft anyway?")
                          .arg(findings.size())
                          .arg(shown.join(QLatin1Char('\n')));
    return promoteConfirm_ && promoteConfirm_(q);
}

bool SessionControlsBar::start() {
    if (leftSong()) return false;
    if (runGoing()) return false;
    if (!session_) return false;
    stoppedRun_.clear();
    return finish(controls_.start(*session_, mg::orch::TaskActor::user()), tr("Run started."), tr("Nothing was sent."));
}

bool SessionControlsBar::pause() {
    if (leftSong()) return false;
    if (runGoing()) return pauseRun();
    if (!session_) return false;
    const QString notKept = keepTyped();  // first: the record of the pause takes over what is stored
    const bool done = finish(controls_.pause(*session_, mg::orch::TaskActor::user()), tr("Pause requested."));
    addToStatus(notKept);
    return done;
}

bool SessionControlsBar::resume() {
    if (leftSong()) return false;
    if (runGoing()) return resumeRun();
    if (!session_) return false;
    // MG-3940: the resume choice. Not now changes nothing (no controls call); Resume runs the existing path only.
    if (items_) {
        auto read = items_(*session_);
        if (!read.ok()) {
            setStatus(tr("Nothing was resumed: the saved session could not be read: %1").arg(QString::fromStdString(read.error().message)));
            return false;
        }
        std::vector<ResumeItem> items = std::move(read).take();
        if (items.empty()) {
            setStatus(tr("Nothing to resume."));
            return false;
        }
        std::optional<QSize> available;
        if (screen_) {
            available = screen_();
        } else {
            QScreen* sc = QGuiApplication::screenAt(window()->geometry().center());
            if (!sc) sc = screen();
            if (sc) available = sc->availableGeometry().size();
        }
        ResumeChoiceDialog choice(std::move(items), available, this);
        const bool go = chooser_ ? chooser_(choice) : choice.exec() == QDialog::Accepted;
        if (!go) {
            setStatus(tr("Nothing was resumed."));
            return false;
        }
    }
    if (!finish(controls_.resume(*session_, mg::orch::TaskActor::user(), !run_ || run_->savedRunAsksModel(QString::fromStdString(session_->str()))), tr("Resumed from the saved records."), tr("Nothing more was sent."))) return false;
    if (run_ && run_->resumeInfo().available && run_->resumeInfo().session == QString::fromStdString(session_->str()))  // MG-4749
        setStatus(statusText() + QLatin1Char(' ') + tr("No AI request is sent yet: choose Resume interrupted run in the Session tab."));
    return true;
}

bool SessionControlsBar::cancel() {
    if (leftSong()) return false;
    if (runGoing()) return cancelRun();
    if (!session_) return false;
    if (confirm_ && !confirm_(tr("Cancel the run? Finished results and candidates are kept; unfinished tasks are cancelled.")))
        return false;
    return finish(controls_.cancel(*session_, mg::orch::TaskActor::user()), tr("Run cancelled."));
}

bool SessionControlsBar::saveAndClose() {
    if (leftSong()) return false;
    if (runGoing()) return closeWithRun();
    if (!session_) return false;
    const QString notKept = keepTyped();  // MG-4387: first, as at Pause
    auto r = controls_.saveAndClose(*session_, mg::orch::TaskActor::user());
    if (!r.ok()) {
        refresh();  // first: it writes the state's own sentence, which hid the reason (MG-4405)
        setStatus(tr("Not closed: %1").arg(QString::fromStdString(r.error().message)));
        addToStatus(notKept);
        return false;
    }
    refresh();
    QString text = tr("Saved. The studio closes now.");
    if (!r.value().running.empty())
        text += QLatin1Char(' ') + tr("%1 task(s) were still running; on reopening they are shown as interrupted or uncertain, and nothing runs until you resume.")
                                       .arg(r.value().running.size());
    if (r.value().pendingDecisions > 0) text += QLatin1Char(' ') + tr("%1 request(s) still wait for your decision.").arg(r.value().pendingDecisions);
    setStatus(text);
    addToStatus(notKept);
    emit closeRequested();
    return true;
}

void SessionControlsBar::closeRefused() {
    refresh();
    QString text = tr("Saved, but the studio stayed open.");
    if ((runGoing() && run_->isPaused()) || (state_ && state_->status == mg::ws::SessionStatus::Paused)) text += QLatin1Char(' ') + tr("The run is paused; Resume goes on.");
    setStatus(text);
    addToStatus(keepTyped());  // MG-4387: true now, not at the press
}

void SessionControlsBar::openedAgain() {
    if (session_ && !runGoing() && state_ && state_->started && state_->count(mg::orch::TaskState::Running) == 0) (void)reopen();
}

bool SessionControlsBar::reopen() {
    if (!session_) return false;
    auto r = controls_.reopen(*session_);
    if (!r.ok()) {
        setStatus(tr("The session could not be reopened: %1").arg(QString::fromStdString(r.error().message)));
        return false;
    }
    showState(r.value().state);
    QString text = QString::fromStdString(mg::orch::sessionStatusText(r.value().state));
    if (!r.value().recovery.moved.empty())
        text = tr("%1 task(s) were running when the project was closed and are marked interrupted or uncertain. ").arg(r.value().recovery.moved.size()) + text;
    setStatus(text);
    return true;
}

QString SessionControlsBar::statusText() const { return status_->text(); }
QString SessionControlsBar::countsText() const { return counts_->text(); }

}  // namespace mg::gui
