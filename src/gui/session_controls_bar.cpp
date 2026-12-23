#include "session_controls_bar.h"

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
    resume_ = new QPushButton(tr("&Resume"), this);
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
    refresh();
}

void SessionControlsBar::refresh() {
    if (!session_) return;
    auto s = controls_.state(*session_);
    if (!s.ok()) {
        setStatus(tr("The session could not be read: %1").arg(QString::fromStdString(s.error().message)));
        return;
    }
    showState(s.value());
    setStatus(QString::fromStdString(mg::orch::sessionStatusText(s.value())));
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
        b->setEnabled(a.available);
        const QString why = a.available ? QString() : tr("Not available: %1").arg(QString::fromStdString(a.reason));
        b->setToolTip(why);
        b->setProperty("unavailableReason", why);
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

bool SessionControlsBar::finish(const mg::Result<mg::orch::SessionControlState>& r, const QString& done) {
    if (!r.ok()) {
        refresh();  // first: it writes the state's own sentence
        setStatus(tr("Not done: %1").arg(QString::fromStdString(r.error().message)));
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

bool SessionControlsBar::promote() {
    if (!session_ || !promoter_) {
        setStatus(tr("Not promoted: no session chosen."));
        return false;
    }
    const bool yes = !promoteConfirm_ || promoteConfirm_(tr("Promote the session's draft into main? The draft's changes are merged into main; edits made on "
                                             "main since the draft started are kept, and conflicting changes stop the promotion. "
                                             "The draft and its history are kept."));
    if (!yes) {
        setStatus(tr("Not promoted; main is unchanged."));
        return false;
    }
    auto r = promoter_(*session_);
    if (!r.ok()) {
        refresh();
        setStatus(tr("Not promoted: %1. Main is unchanged.").arg(QString::fromStdString(r.error().message)));
        return false;
    }
    refresh();
    setStatus(tr("Promoted: %1").arg(r.value()));
    return true;
}

bool SessionControlsBar::start() {
    if (!session_) return false;
    return finish(controls_.start(*session_, mg::orch::TaskActor::user()), tr("Run started."));
}

bool SessionControlsBar::pause() {
    if (!session_) return false;
    return finish(controls_.pause(*session_, mg::orch::TaskActor::user()), tr("Pause requested."));
}

bool SessionControlsBar::resume() {
    if (!session_) return false;
    // MG-3940: the resume choice. Not now changes nothing (no controls call); Resume runs the existing path only.
    if (items_) {
        std::vector<ResumeItem> items = items_(*session_);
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
    return finish(controls_.resume(*session_, mg::orch::TaskActor::user()), tr("Resumed from the saved records."));
}

bool SessionControlsBar::cancel() {
    if (!session_) return false;
    if (confirm_ && !confirm_(tr("Cancel the run? Finished results and candidates are kept; unfinished tasks are cancelled.")))
        return false;
    return finish(controls_.cancel(*session_, mg::orch::TaskActor::user()), tr("Run cancelled."));
}

bool SessionControlsBar::saveAndClose() {
    if (!session_) return false;
    auto r = controls_.saveAndClose(*session_, mg::orch::TaskActor::user());
    if (!r.ok()) {
        refresh();  // first: it writes the state's own sentence, which hid the reason (MG-4405)
        setStatus(tr("Not closed: %1").arg(QString::fromStdString(r.error().message)));
        return false;
    }
    refresh();
    QString text = tr("Saved. The studio closes now.");
    if (!r.value().running.empty())
        text += QLatin1Char(' ') + tr("%1 task(s) were still running; on reopening they are shown as interrupted or uncertain, and nothing runs until you resume.")
                                       .arg(r.value().running.size());
    if (r.value().pendingDecisions > 0) text += QLatin1Char(' ') + tr("%1 request(s) still wait for your decision.").arg(r.value().pendingDecisions);
    setStatus(text);
    emit closeRequested();
    return true;
}

void SessionControlsBar::closeRefused() {
    refresh();
    QString text = tr("Saved, but the studio stayed open.");
    if (state_ && state_->status == mg::ws::SessionStatus::Paused) text += QLatin1Char(' ') + tr("The run is paused; Resume goes on.");
    setStatus(text);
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
